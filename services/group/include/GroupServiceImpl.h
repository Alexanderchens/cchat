#ifndef CHAT_GROUP_GROUP_SERVICE_IMPL_H
#define CHAT_GROUP_GROUP_SERVICE_IMPL_H

#include "group.grpc.pb.h"
#include <grpcpp/grpcpp.h>
// 包含完整的类定义，因为方法体中需要访问成员函数
#include "DatabaseManager.h"
#include "RedisClient.h"

namespace chat {
namespace group {

// 使用完全限定名避免与protobuf生成的类冲突
class GroupServiceImpl : public ::chat::group::GroupService::Service {
public:
    GroupServiceImpl(DatabaseManager* db_mgr, RedisClient* redis_client);
    
    grpc::Status CreateGroup(grpc::ServerContext* context,
                            const chat::group::CreateGroupRequest* request,
                            chat::group::CreateGroupResponse* response) override;
    
    grpc::Status DeleteGroup(grpc::ServerContext* context,
                            const chat::group::DeleteGroupRequest* request,
                            chat::group::DeleteGroupResponse* response) override;
    
    grpc::Status JoinGroup(grpc::ServerContext* context,
                          const chat::group::JoinGroupRequest* request,
                          chat::group::JoinGroupResponse* response) override;
    
    grpc::Status LeaveGroup(grpc::ServerContext* context,
                           const chat::group::LeaveGroupRequest* request,
                           chat::group::LeaveGroupResponse* response) override;
    
    grpc::Status GetGroupInfo(grpc::ServerContext* context,
                             const chat::group::GetGroupInfoRequest* request,
                             chat::group::GetGroupInfoResponse* response) override;
    
    grpc::Status GetGroupMembers(grpc::ServerContext* context,
                                const chat::group::GetGroupMembersRequest* request,
                                chat::group::GetGroupMembersResponse* response) override;
    
    grpc::Status GetUserGroups(grpc::ServerContext* context,
                              const chat::group::GetUserGroupsRequest* request,
                              chat::group::GetUserGroupsResponse* response) override;
    
private:
    DatabaseManager* db_mgr_;
    RedisClient* redis_client_;
    
    std::string generateGroupId();
    void invalidateCache(const std::string& group_id);
};

} // namespace group
} // namespace chat

#endif // CHAT_GROUP_GROUP_SERVICE_IMPL_H

