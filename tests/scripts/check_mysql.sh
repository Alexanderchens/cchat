#!/bin/bash

# MySQL连接检查脚本
# 帮助用户找到正确的MySQL密码

echo "Checking MySQL connection..."

# 尝试常见的密码
PASSWORDS=("password" "root" "rootpassword" "123456" "")

for pwd in "${PASSWORDS[@]}"; do
    if mysql -u root -p"$pwd" -e "SELECT 1" 2>/dev/null; then
        echo ""
        echo "✓ Found MySQL password!"
        echo "  Password: ${pwd:-'(empty)'}"
        echo ""
        echo "To use this password, run:"
        echo "  export DB_PASSWORD=\"$pwd\""
        echo "  ./tests/scripts/e2e_test.sh"
        exit 0
    fi
done

echo ""
echo "✗ Could not connect to MySQL with common passwords."
echo ""
echo "Please set the DB_PASSWORD environment variable:"
echo "  export DB_PASSWORD=your_mysql_password"
echo "  ./tests/scripts/e2e_test.sh"
echo ""
echo "Or test manually:"
echo "  mysql -u root -p -e 'SELECT 1'"
exit 1

