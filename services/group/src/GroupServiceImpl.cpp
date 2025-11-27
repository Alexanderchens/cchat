#include "GroupServiceImpl.h"
#include "Logger.h"
#include <random>
#include <sstream>
#include <iomanip>
#include <ctime>

namespace chat {
namespace group {

GroupServiceImpl::GroupServiceImpl(DatabaseManager* db_mgr, RedisClient* redis_client)
    : db_mgr_(db_mgr)
    , redis_client_(redis_client) {
}

std::string GroupServiceImpl::generateGroupId() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 15);
    
    std::ostringstream oss;
    oss << "group_";
    oss << std::hex;
    for (int i = 0; i < 16; ++i) {
        oss << dis(gen);
    }
    return oss.str();
}

void GroupServiceImpl::invalidateCache(const std::string& group_id) {
    std::string cache_key = "group:" + group_id;
    redis_client_->del(cache_key);
    
    std::string members_key = "group_members:" + group_id;
    redis_client_->del(members_key);
}

grpc::Status GroupServiceImpl::CreateGroup(grpc::ServerContext* context,
                                          const chat::group::CreateGroupRequest* request,
                                          chat::group::CreateGroupResponse* response) {
    LOG_INFO("CreateGroup request from " + request->creator());
    
    // 验证输入
    if (request->group_name().empty()) {
        response->set_success(false);
        response->set_message("Group name cannot be empty");
        return grpc::Status::OK;
    }
    
    if (request->group_name().length() > 100) {
        response->set_success(false);
        response->set_message("Group name too long (max 100 characters)");
        return grpc::Status::OK;
    }
    
    // 生成群组ID
    std::string group_id = generateGroupId();
    
    // 保存到数据库
    if (!db_mgr_->saveGroup(group_id, request->group_name(), request->creator(),
                            request->description(), time(nullptr))) {
        LOG_ERROR("Failed to save group to database");
        response->set_success(false);
        response->set_message("Failed to create group");
        return grpc::Status::OK;
    }
    
    // 添加创建者为成员
    if (!db_mgr_->addGroupMember(group_id, request->creator(), "creator", time(nullptr))) {
        LOG_ERROR("Failed to add creator as member");
        // 继续，即使添加成员失败
    }
    
    response->set_success(true);
    response->set_message("Group created successfully");
    response->set_group_id(group_id);
    
    LOG_INFO("Group created: " + group_id + " by " + request->creator());
    return grpc::Status::OK;
}

grpc::Status GroupServiceImpl::DeleteGroup(grpc::ServerContext* context,
                                          const chat::group::DeleteGroupRequest* request,
                                          chat::group::DeleteGroupResponse* response) {
    LOG_INFO("DeleteGroup request for " + request->group_id() + " by " + request->requester());
    
    // 检查是否为创建者
    auto group_info_data = db_mgr_->loadGroup(request->group_id());
    if (!group_info_data) {
        response->set_success(false);
        response->set_message("Group not found");
        return grpc::Status::OK;
    }
    
    if (group_info_data->creator != request->requester()) {
        response->set_success(false);
        response->set_message("Only the creator can delete the group");
        return grpc::Status::OK;
    }
    
    // 删除群组（级联删除成员）
    if (!db_mgr_->deleteGroup(request->group_id())) {
        LOG_ERROR("Failed to delete group");
        response->set_success(false);
        response->set_message("Failed to delete group");
        return grpc::Status::OK;
    }
    
    // 清除缓存
    invalidateCache(request->group_id());
    
    response->set_success(true);
    response->set_message("Group deleted successfully");
    
    LOG_INFO("Group deleted: " + request->group_id());
    return grpc::Status::OK;
}

grpc::Status GroupServiceImpl::JoinGroup(grpc::ServerContext* context,
                                         const chat::group::JoinGroupRequest* request,
                                         chat::group::JoinGroupResponse* response) {
    LOG_INFO("JoinGroup request: " + request->username() + " -> " + request->group_id());
    
    // 检查群组是否存在
    auto group_info_data = db_mgr_->loadGroup(request->group_id());
    if (!group_info_data) {
        response->set_success(false);
        response->set_message("Group not found");
        return grpc::Status::OK;
    }
    
    // 检查是否已经是成员
    if (db_mgr_->isGroupMember(request->group_id(), request->username())) {
        response->set_success(false);
        response->set_message("Already a member of this group");
        return grpc::Status::OK;
    }
    
    // 添加成员
    if (!db_mgr_->addGroupMember(request->group_id(), request->username(), "member", time(nullptr))) {
        LOG_ERROR("Failed to add group member");
        response->set_success(false);
        response->set_message("Failed to join group");
        return grpc::Status::OK;
    }
    
    // 清除缓存
    invalidateCache(request->group_id());
    
    response->set_success(true);
    response->set_message("Joined group successfully");
    
    LOG_INFO("User " + request->username() + " joined group " + request->group_id());
    return grpc::Status::OK;
}

grpc::Status GroupServiceImpl::LeaveGroup(grpc::ServerContext* context,
                                          const chat::group::LeaveGroupRequest* request,
                                          chat::group::LeaveGroupResponse* response) {
    LOG_INFO("LeaveGroup request: " + request->username() + " -> " + request->group_id());
    
    // 检查是否是成员
    if (!db_mgr_->isGroupMember(request->group_id(), request->username())) {
        response->set_success(false);
        response->set_message("Not a member of this group");
        return grpc::Status::OK;
    }
    
    // 检查是否是创建者
    auto group_info_data = db_mgr_->loadGroup(request->group_id());
    if (group_info_data && group_info_data->creator == request->username()) {
        response->set_success(false);
        response->set_message("Creator cannot leave the group");
        return grpc::Status::OK;
    }
    
    // 移除成员
    if (!db_mgr_->removeGroupMember(request->group_id(), request->username())) {
        LOG_ERROR("Failed to remove group member");
        response->set_success(false);
        response->set_message("Failed to leave group");
        return grpc::Status::OK;
    }
    
    // 检查群组是否为空，如果为空则删除群组
    int member_count = db_mgr_->getGroupMemberCount(request->group_id());
    if (member_count == 0) {
        LOG_INFO("Group " + request->group_id() + " is empty, deleting it");
        if (!db_mgr_->deleteGroup(request->group_id())) {
            LOG_ERROR("Failed to delete empty group: " + request->group_id());
        } else {
            LOG_INFO("Empty group deleted: " + request->group_id());
        }
    }
    
    // 清除缓存
    invalidateCache(request->group_id());
    
    response->set_success(true);
    response->set_message("Left group successfully");
    
    LOG_INFO("User " + request->username() + " left group " + request->group_id());
    return grpc::Status::OK;
}

grpc::Status GroupServiceImpl::GetGroupInfo(grpc::ServerContext* context,
                                            const chat::group::GetGroupInfoRequest* request,
                                            chat::group::GetGroupInfoResponse* response) {
    // 尝试从缓存获取
    std::string cache_key = "group:" + request->group_id();
    std::string cached = redis_client_->get(cache_key);
    
    if (!cached.empty()) {
        // TODO: 反序列化缓存数据
    }
    
    // 从数据库加载
    auto group_info_data = db_mgr_->loadGroup(request->group_id());
    if (!group_info_data) {
        response->set_success(false);
        return grpc::Status::OK;
    }
    
    // 获取成员数量
    int member_count = db_mgr_->getGroupMemberCount(request->group_id());
    
    response->set_success(true);
    auto* group = response->mutable_group();
    group->set_group_id(group_info_data->group_id);
    group->set_group_name(group_info_data->group_name);
    group->set_creator(group_info_data->creator);
    group->set_description(group_info_data->description);
    group->set_created_at(group_info_data->created_at);
    group->set_member_count(member_count);
    
    // 缓存结果（5分钟）
    // TODO: 序列化并缓存
    
    return grpc::Status::OK;
}

grpc::Status GroupServiceImpl::GetGroupMembers(grpc::ServerContext* context,
                                               const chat::group::GetGroupMembersRequest* request,
                                               chat::group::GetGroupMembersResponse* response) {
    auto members = db_mgr_->loadGroupMembers(request->group_id());
    
    response->set_success(true);
    for (const auto& member_data : members) {
        auto* m = response->add_members();
        m->set_username(member_data.username);
        m->set_role(member_data.role);
        m->set_joined_at(member_data.joined_at);
    }
    
    return grpc::Status::OK;
}

grpc::Status GroupServiceImpl::GetUserGroups(grpc::ServerContext* context,
                                             const chat::group::GetUserGroupsRequest* request,
                                             chat::group::GetUserGroupsResponse* response) {
    auto groups = db_mgr_->loadUserGroups(request->username());
    
    response->set_success(true);
    for (const auto& group : groups) {
        auto* g = response->add_groups();
        g->set_group_id(group.group_id);
        g->set_group_name(group.group_name);
        g->set_joined_at(group.joined_at);
    }
    
    return grpc::Status::OK;
}

} // namespace group
} // namespace chat

