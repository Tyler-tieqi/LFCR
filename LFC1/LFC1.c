#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <direct.h>

// 定义文件夹名称
#define RECORDS_FOLDER "lost_and_found_records"

// 定义用户类型
#define SUPER_ADMIN 0   // 超级管理员，初始账号，可创建所有类型用户
#define ADMIN 1         // 普通管理员，不可创建用户
#define STUDENT 2       // 学生用户

// 定义物品类型
#define STORAGE 1       // 存储设备
#define BOOK 2          // 书籍
#define STATIONERY 3    // 文具
#define OTHER 4         // 其他

// 物品结构体
typedef struct {
    int id;                  // 物品ID
    char name[50];           // 物品名称
    int type;                // 物品类型
    char model[50];          // 型号/特征
    char description[200];   // 物品描述
    char location[100];      // 发现地点
    char lost_date[20];      // 遗失日期
    char finder[20];         // 登记人
    int confirmed;           // 0-未确认，1-已确认

    // 认领信息
    int claimed;             // 0-未认领，1-已认领
    char claimant_id[20];    // 认领人学号
    char claimant_phone[20]; // 认领人电话
    char claim_date[20];     // 认领日期
} LostItem;

// 用户结构体
typedef struct {
    char username[20];
    char password[20];
    int type;  // 0-超级管理员，1-普通管理员，2-学生
} User;

// 全局变量
LostItem items[1000];  // 最多存储1000个物品
int itemCount = 0;
User users[50] = {     // 预设用户，初始只有超级管理员
    {"superadmin", "super123", SUPER_ADMIN}
};
int userCount = 1;

// 函数声明
User* login();
void createRecordsFolder();
void loadAllData();
void saveItemToFile(LostItem* item);
void registerItem(User* user);
void confirmItem(User* admin);
void queryItems();
void sortItems();
void claimItem(User* user);
void getCurrentDate(char* date);
void typeToString(int type, char* str);
void trimWhitespace(char* str);
void buildFilePath(const char* filename, char* fullPath);
void manageUsers(User* superAdmin);
int isUsernameExists(const char* username);
void mainMenu(User* currentUser);  // 主菜单函数

int main() {
    // 创建记录文件夹
    createRecordsFolder();

    // 加载已保存的数据
    loadAllData();

    while (1) {
        // 用户登录
        User* currentUser = login();
        if (currentUser == NULL) {
            printf("是否退出程序？(1-是 0-否): ");
            int choice;
            if (scanf("%d", &choice) == 1 && choice == 1) {
                printf("程序退出！\n");
                return 0;
            }
            getchar();  // 吸收换行符
            continue;
        }

        // 显示主菜单
        mainMenu(currentUser);
    }

    return 0;
}

// 主菜单函数
void mainMenu(User* currentUser) {
    int choice;

    while (1) {
        printf("\n===== 机房失物招领系统 =====\n");
        printf("1. 登记物品\n");
        if (currentUser->type == SUPER_ADMIN || currentUser->type == ADMIN) {
            printf("2. 确认物品\n");
        }
        // 只有超级管理员可以看到用户管理选项
        if (currentUser->type == SUPER_ADMIN) {
            printf("3. 用户管理\n");
        }
        printf(currentUser->type == SUPER_ADMIN ? "4. 查询物品\n" : "3. 查询物品\n");
        printf(currentUser->type == SUPER_ADMIN ? "5. 物品排序\n" : "4. 物品排序\n");
        printf(currentUser->type == SUPER_ADMIN ? "6. 物品认领\n" : "5. 物品认领\n");
        printf(currentUser->type == SUPER_ADMIN ? "7. 退出登录\n" : "6. 退出登录\n");
        printf(currentUser->type == SUPER_ADMIN ? "0. 退出程序\n" : "0. 退出程序\n");

        printf("请选择操作: ");

        if (scanf("%d", &choice) != 1) {
            printf("输入错误，请重新输入数字！\n");
            while (getchar() != '\n'); // 清除输入缓冲区
            continue;
        }
        getchar();  // 吸收换行符

        // 根据用户类型处理不同的菜单选项
        if (currentUser->type == SUPER_ADMIN) {
            switch (choice) {
            case 1: registerItem(currentUser); break;
            case 2: confirmItem(currentUser); break;
            case 3: manageUsers(currentUser); break;
            case 4: queryItems(); break;
            case 5: sortItems(); break;
            case 6: claimItem(currentUser); break;
            case 7: // 退出登录
                printf("已退出登录！\n");
                return;
            case 0: // 退出程序
                printf("谢谢使用，再见！\n");
                exit(0);
            default:
                printf("无效的选择，请重新输入！\n");
            }
        }
        else {
            switch (choice) {
            case 1: registerItem(currentUser); break;
            case 2:
                if (currentUser->type == ADMIN) {
                    confirmItem(currentUser);
                }
                else {
                    printf("权限不足，只有管理员可以执行此操作！\n");
                }
                break;
            case 3: queryItems(); break;
            case 4: sortItems(); break;
            case 5: claimItem(currentUser); break;
            case 6: // 退出登录
                printf("已退出登录！\n");
                return;
            case 0: // 退出程序
                printf("谢谢使用，再见！\n");
                exit(0);
            default:
                printf("无效的选择，请重新输入！\n");
            }
        }
    }
}

// 用户管理功能（仅超级管理员可用）
void manageUsers(User* superAdmin) {
    // 验证是否为超级管理员
    if (superAdmin->type != SUPER_ADMIN) {
        printf("权限不足，只有超级管理员可以管理用户！\n");
        return;
    }

    int choice;
    while (1) {
        printf("\n===== 用户管理 =====\n");
        printf("1. 查看所有用户\n");
        printf("2. 添加新管理员\n");
        printf("3. 添加新学生\n");
        printf("0. 返回主菜单\n");
        printf("请选择操作: ");

        if (scanf("%d", &choice) != 1) {
            printf("输入错误，请重新输入数字！\n");
            while (getchar() != '\n'); // 清除输入缓冲区
            continue;
        }
        getchar();  // 吸收换行符

        switch (choice) {
        case 1: // 查看所有用户
            printf("\n===== 所有用户列表 =====\n");
            printf("ID\t用户名\t\t用户类型\n");
            printf("--------------------------------\n");
            for (int i = 0; i < userCount; i++) {
                printf("%d\t%s\t\t", i + 1, users[i].username);
                if (users[i].type == SUPER_ADMIN) {
                    printf("超级管理员\n");
                }
                else if (users[i].type == ADMIN) {
                    printf("普通管理员\n");
                }
                else {
                    printf("学生\n");
                }
            }
            break;

        case 2: // 添加新管理员
            if (userCount >= 50) {
                printf("用户数量已达上限，无法添加新用户！\n");
                break;
            }

            char username[20], password[20];
            printf("\n===== 添加新管理员 =====\n");
            printf("请输入用户名: ");
            if (fgets(username, 20, stdin) != NULL) {
                trimWhitespace(username);
            }
            else {
                printf("输入错误！\n");
                break;
            }

            // 检查用户名是否已存在
            if (isUsernameExists(username)) {
                printf("用户名已存在，请选择其他用户名！\n");
                break;
            }

            printf("请输入密码: ");
            if (fgets(password, 20, stdin) != NULL) {
                trimWhitespace(password);
            }
            else {
                printf("输入错误！\n");
                break;
            }

            // 添加新管理员（普通管理员，type=1）
            strcpy(users[userCount].username, username);
            strcpy(users[userCount].password, password);
            users[userCount].type = ADMIN;
            userCount++;

            printf("新管理员添加成功！\n");
            break;

        case 3: // 添加新学生
            if (userCount >= 50) {
                printf("用户数量已达上限，无法添加新用户！\n");
                break;
            }

            char stuUsername[20], stuPassword[20];
            printf("\n===== 添加新学生 =====\n");
            printf("请输入用户名: ");
            if (fgets(stuUsername, 20, stdin) != NULL) {
                trimWhitespace(stuUsername);
            }
            else {
                printf("输入错误！\n");
                break;
            }

            // 检查用户名是否已存在
            if (isUsernameExists(stuUsername)) {
                printf("用户名已存在，请选择其他用户名！\n");
                break;
            }

            printf("请输入密码: ");
            if (fgets(stuPassword, 20, stdin) != NULL) {
                trimWhitespace(stuPassword);
            }
            else {
                printf("输入错误！\n");
                break;
            }

            // 添加新学生（type=2）
            strcpy(users[userCount].username, stuUsername);
            strcpy(users[userCount].password, stuPassword);
            users[userCount].type = STUDENT;
            userCount++;

            printf("新学生添加成功！\n");
            break;

        case 0: // 返回主菜单
            return;

        default:
            printf("无效的选择，请重新输入！\n");
        }
    }
}

// 检查用户名是否已存在
int isUsernameExists(const char* username) {
    for (int i = 0; i < userCount; i++) {
        if (strcmp(users[i].username, username) == 0) {
            return 1; // 已存在
        }
    }
    return 0; // 不存在
}

// 创建记录文件夹
void createRecordsFolder() {
    int result = _mkdir(RECORDS_FOLDER);
    if (result == 0) {
        printf("成功创建记录文件夹: %s\n", RECORDS_FOLDER);
    }
    else if (errno == EEXIST) {
        printf("记录文件夹已存在: %s\n", RECORDS_FOLDER);
    }
    else {
        printf("创建记录文件夹失败！错误代码: %d\n", errno);
        printf("程序将继续运行，但数据可能无法正常保存。\n");
    }
}

// 构建完整文件路径
void buildFilePath(const char* filename, char* fullPath) {
    sprintf(fullPath, "%s/%s", RECORDS_FOLDER, filename);
}

// 用户登录
User* login() {
    char username[20], password[20];
    int i;

    printf("\n===== 用户登录 =====\n");
    printf("请输入用户名: ");
    if (fgets(username, 20, stdin) != NULL) {
        trimWhitespace(username);
    }
    else {
        return NULL;
    }

    printf("请输入密码: ");
    if (fgets(password, 20, stdin) != NULL) {
        trimWhitespace(password);
    }
    else {
        return NULL;
    }

    // 验证用户
    for (i = 0; i < userCount; i++) {
        if (strcmp(users[i].username, username) == 0 &&
            strcmp(users[i].password, password) == 0) {
            printf("登录成功！欢迎您，");
            if (users[i].type == SUPER_ADMIN) {
                printf("超级管理员");
            }
            else if (users[i].type == ADMIN) {
                printf("管理员");
            }
            else {
                printf("值日同学");
            }
            printf("\n");
            return &users[i];
        }
    }

    printf("用户名或密码错误！\n");
    return NULL;
}

// 加载所有保存的数据
void loadAllData() {
    itemCount = 0;
    printf("正在加载历史数据...\n");

    // 尝试加载今天的文件
    char today[20];
    getCurrentDate(today);
    char filename[30], fullPath[100];
    sprintf(filename, "%s.txt", today);
    buildFilePath(filename, fullPath);

    FILE* file = fopen(fullPath, "r");
    if (file != NULL) {
        LostItem item;
        while (fread(&item, sizeof(LostItem), 1, file) == 1) {
            if (itemCount < 1000) {
                items[itemCount++] = item;
            }
            else {
                break;
            }
        }
        fclose(file);
        printf("成功从 %s 加载 %d 条数据\n", fullPath, itemCount);
    }
    else {
        printf("没有找到今天的记录文件，将创建新文件\n");
    }
}

// 将物品保存到文件
void saveItemToFile(LostItem* item) {
    char filename[30], fullPath[100];
    sprintf(filename, "%s.txt", item->lost_date);
    buildFilePath(filename, fullPath);

    FILE* file = fopen(fullPath, "ab");
    if (file == NULL) {
        printf("保存文件失败！路径: %s\n", fullPath);
        return;
    }

    fwrite(item, sizeof(LostItem), 1, file);
    fclose(file);
    printf("物品信息已保存到 %s\n", fullPath);
}

// 登记物品
void registerItem(User* user) {
    if (itemCount >= 1000) {
        printf("物品数量已达上限，无法登记新物品！\n");
        return;
    }

    LostItem* item = &items[itemCount];
    item->id = itemCount + 1;

    printf("\n===== 物品登记 =====\n");
    printf("请输入物品名称: ");
    if (fgets(item->name, 50, stdin) != NULL) {
        trimWhitespace(item->name);
    }

    printf("请选择物品类型:\n");
    printf("1. 存储设备 (U盘、移动硬盘等)\n");
    printf("2. 书籍\n");
    printf("3. 文具\n");
    printf("4. 其他\n");
    printf("请选择: ");
    int typeChoice;
    if (scanf("%d", &typeChoice) == 1 && typeChoice >= 1 && typeChoice <= 4) {
        item->type = typeChoice;
    }
    else {
        item->type = OTHER;
        printf("输入无效，默认设为其他类型\n");
    }
    getchar();  // 吸收换行符

    printf("请输入物品型号/特征: ");
    if (fgets(item->model, 50, stdin) != NULL) {
        trimWhitespace(item->model);
    }

    printf("请输入物品描述: ");
    if (fgets(item->description, 200, stdin) != NULL) {
        trimWhitespace(item->description);
    }

    printf("请输入发现地点: ");
    if (fgets(item->location, 100, stdin) != NULL) {
        trimWhitespace(item->location);
    }

    // 获取当前日期作为遗失日期
    getCurrentDate(item->lost_date);

    // 记录登记人
    strcpy(item->finder, user->username);

    // 设置确认状态（超级管理员和普通管理员都可以直接确认）
    item->confirmed = (user->type == SUPER_ADMIN || user->type == ADMIN) ? 1 : 0;

    // 初始化认领状态
    item->claimed = 0;
    item->claimant_id[0] = '\0';
    item->claimant_phone[0] = '\0';
    item->claim_date[0] = '\0';

    // 保存到文件
    saveItemToFile(item);

    printf("物品登记成功！%s\n",
        (user->type == SUPER_ADMIN || user->type == ADMIN) ? "（已自动确认）" : "（等待管理员确认）");

    itemCount++;
}

// 管理员确认物品
void confirmItem(User* admin) {
    // 只有超级管理员和普通管理员可以确认物品
    if (admin->type != SUPER_ADMIN && admin->type != ADMIN) {
        printf("权限不足，只有管理员可以确认物品！\n");
        return;
    }

    int itemId, i;

    // 显示所有待确认物品
    printf("\n===== 待确认物品列表 =====\n");
    int count = 0;
    for (i = 0; i < itemCount; i++) {
        if (items[i].confirmed == 0) {
            printf("ID: %d, 名称: %s, 发现地点: %s, 登记人: %s\n",
                items[i].id, items[i].name, items[i].location, items[i].finder);
            count++;
        }
    }

    if (count == 0) {
        printf("没有待确认的物品！\n");
        return;
    }

    printf("\n请输入要确认的物品ID: ");
    if (scanf("%d", &itemId) != 1) {
        printf("输入错误，请输入有效的物品ID！\n");
        while (getchar() != '\n'); // 清除输入缓冲区
        return;
    }
    getchar();  // 吸收换行符

    for (i = 0; i < itemCount; i++) {
        if (items[i].id == itemId && items[i].confirmed == 0) {
            items[i].confirmed = 1;
            printf("物品ID %d 已确认！\n", itemId);

            // 更新文件中的物品信息
            char filename[30], fullPath[100];
            sprintf(filename, "%s.txt", items[i].lost_date);
            buildFilePath(filename, fullPath);

            FILE* file = fopen(fullPath, "wb");
            if (file != NULL) {
                for (int j = 0; j < itemCount; j++) {
                    if (strcmp(items[j].lost_date, items[i].lost_date) == 0) {
                        fwrite(&items[j], sizeof(LostItem), 1, file);
                    }
                }
                fclose(file);
            }
            return;
        }
    }

    printf("未找到ID为 %d 的待确认物品！\n", itemId);
}

// 查询物品
void queryItems() {
    int choice, i, count = 0;
    char keyword[200];
    char startDate[20], endDate[20];
    int typeChoice;

    printf("\n===== 物品查询 =====\n");
    printf("1. 按地点查询\n");
    printf("2. 按日期区间查询\n");
    printf("3. 按物品种类查询\n");
    printf("4. 按型号/特征查询\n");
    printf("5. 按认领状态查询\n");
    printf("请选择查询方式: ");

    if (scanf("%d", &choice) != 1 || choice < 1 || choice > 5) {
        printf("无效的选择！\n");
        while (getchar() != '\n'); // 清除输入缓冲区
        return;
    }
    getchar();  // 吸收换行符

    printf("\n===== 查询结果 =====\n");

    switch (choice) {
    case 1: // 按地点查询
        printf("请输入地点关键词: ");
        if (fgets(keyword, 200, stdin) != NULL) {
            trimWhitespace(keyword);
        }

        for (i = 0; i < itemCount; i++) {
            if (items[i].confirmed &&
                strstr(items[i].location, keyword) != NULL) {
                // 显示物品信息
                printf("ID: %d, 名称: %s, 类型: ", items[i].id, items[i].name);
                char typeStr[20];
                typeToString(items[i].type, typeStr);
                printf("%s, 地点: %s, 日期: %s, 状态: %s\n",
                    typeStr, items[i].location, items[i].lost_date,
                    items[i].claimed ? "已认领" : "未认领");
                count++;
            }
        }
        break;

    case 2: // 按日期区间查询
        printf("请输入开始日期 (YYYY-MM-DD): ");
        if (fgets(startDate, 20, stdin) != NULL) {
            trimWhitespace(startDate);
        }

        printf("请输入结束日期 (YYYY-MM-DD): ");
        if (fgets(endDate, 20, stdin) != NULL) {
            trimWhitespace(endDate);
        }

        for (i = 0; i < itemCount; i++) {
            if (items[i].confirmed &&
                strcmp(items[i].lost_date, startDate) >= 0 &&
                strcmp(items[i].lost_date, endDate) <= 0) {
                // 显示物品信息
                printf("ID: %d, 名称: %s, 类型: ", items[i].id, items[i].name);
                char typeStr[20];
                typeToString(items[i].type, typeStr);
                printf("%s, 地点: %s, 日期: %s, 状态: %s\n",
                    typeStr, items[i].location, items[i].lost_date,
                    items[i].claimed ? "已认领" : "未认领");
                count++;
            }
        }
        break;

    case 3: // 按物品种类查询
        printf("请选择物品类型:\n");
        printf("1. 存储设备\n2. 书籍\n3. 文具\n4. 其他\n");
        printf("请选择: ");

        if (scanf("%d", &typeChoice) != 1 || typeChoice < 1 || typeChoice > 4) {
            printf("无效的选择！\n");
            while (getchar() != '\n'); // 清除输入缓冲区
            return;
        }
        getchar();  // 吸收换行符

        for (i = 0; i < itemCount; i++) {
            if (items[i].confirmed && items[i].type == typeChoice) {
                // 显示物品信息
                printf("ID: %d, 名称: %s, 类型: ", items[i].id, items[i].name);
                char typeStr[20];
                typeToString(items[i].type, typeStr);
                printf("%s, 地点: %s, 日期: %s, 状态: %s\n",
                    typeStr, items[i].location, items[i].lost_date,
                    items[i].claimed ? "已认领" : "未认领");
                count++;
            }
        }
        break;

    case 4: // 按型号/特征查询
        printf("请输入型号/特征关键词: ");
        if (fgets(keyword, 200, stdin) != NULL) {
            trimWhitespace(keyword);
        }

        for (i = 0; i < itemCount; i++) {
            if (items[i].confirmed &&
                (strstr(items[i].model, keyword) != NULL ||
                    strstr(items[i].description, keyword) != NULL)) {
                // 显示物品信息
                printf("ID: %d, 名称: %s, 类型: ", items[i].id, items[i].name);
                char typeStr[20];
                typeToString(items[i].type, typeStr);
                printf("%s, 地点: %s, 日期: %s, 状态: %s\n",
                    typeStr, items[i].location, items[i].lost_date,
                    items[i].claimed ? "已认领" : "未认领");
                count++;
            }
        }
        break;

    case 5: // 按认领状态查询
        printf("请选择状态:\n");
        printf("1. 已认领\n2. 未认领\n");
        printf("请选择: ");

        int status;
        if (scanf("%d", &status) != 1 || status < 1 || status > 2) {
            printf("无效的选择！\n");
            while (getchar() != '\n'); // 清除输入缓冲区
            return;
        }
        getchar();  // 吸收换行符

        int targetStatus = (status == 1) ? 1 : 0;
        for (i = 0; i < itemCount; i++) {
            if (items[i].confirmed && items[i].claimed == targetStatus) {
                // 显示物品信息
                printf("ID: %d, 名称: %s, 类型: ", items[i].id, items[i].name);
                char typeStr[20];
                typeToString(items[i].type, typeStr);
                printf("%s, 地点: %s, 日期: %s, 状态: %s\n",
                    typeStr, items[i].location, items[i].lost_date,
                    items[i].claimed ? "已认领" : "未认领");
                count++;
            }
        }
        break;
    }

    printf("\n共找到 %d 个符合条件的物品\n", count);
}

// 物品排序
void sortItems() {
    int choice, i, j;
    LostItem temp;

    printf("\n===== 物品排序 =====\n");
    printf("1. 按物品遗失时间（升序）\n");
    printf("2. 按物品遗失时间（降序）\n");
    printf("3. 按认领时间（升序）\n");
    printf("4. 按认领时间（降序）\n");
    printf("请选择排序方式: ");

    if (scanf("%d", &choice) != 1 || choice < 1 || choice > 4) {
        printf("无效的选择！\n");
        while (getchar() != '\n'); // 清除输入缓冲区
        return;
    }
    getchar();  // 吸收换行符

    // 排序
    for (i = 0; i < itemCount - 1; i++) {
        for (j = 0; j < itemCount - i - 1; j++) {
            int swap = 0;

            if (!items[j].confirmed) continue;
            if (!items[j + 1].confirmed) continue;

            switch (choice) {
            case 1: // 按遗失时间升序
                if (strcmp(items[j].lost_date, items[j + 1].lost_date) > 0) {
                    swap = 1;
                }
                break;
            case 2: // 按遗失时间降序
                if (strcmp(items[j].lost_date, items[j + 1].lost_date) < 0) {
                    swap = 1;
                }
                break;
            case 3: // 按认领时间升序
                // 未认领的排在后面
                if (items[j].claimed && !items[j + 1].claimed) {
                    swap = 0;
                }
                else if (!items[j].claimed && items[j + 1].claimed) {
                    swap = 1;
                }
                else if (items[j].claimed && items[j + 1].claimed) {
                    if (strcmp(items[j].claim_date, items[j + 1].claim_date) > 0) {
                        swap = 1;
                    }
                }
                break;
            case 4: // 按认领时间降序
                // 未认领的排在后面
                if (items[j].claimed && !items[j + 1].claimed) {
                    swap = 0;
                }
                else if (!items[j].claimed && items[j + 1].claimed) {
                    swap = 1;
                }
                else if (items[j].claimed && items[j + 1].claimed) {
                    if (strcmp(items[j].claim_date, items[j + 1].claim_date) < 0) {
                        swap = 1;
                    }
                }
                break;
            }

            if (swap) {
                temp = items[j];
                items[j] = items[j + 1];
                items[j + 1] = temp;
            }
        }
    }

    // 显示排序结果
    printf("\n===== 排序结果 =====\n");
    int count = 0;
    for (i = 0; i < itemCount; i++) {
        if (items[i].confirmed) {
            printf("ID: %d, 名称: %s, 遗失日期: %s, 认领日期: %s, 状态: %s\n",
                items[i].id, items[i].name, items[i].lost_date,
                items[i].claimed ? items[i].claim_date : "未认领",
                items[i].claimed ? "已认领" : "未认领");
            count++;
        }
    }

    printf("\n共显示 %d 个已确认物品\n", count);
}

// 物品认领
void claimItem(User* user) {
    int itemId, i;

    // 显示所有可认领的物品
    printf("\n===== 可认领物品列表 =====\n");
    int count = 0;
    for (i = 0; i < itemCount; i++) {
        if (items[i].confirmed && items[i].claimed == 0) {
            printf("ID: %d, 名称: %s, 类型: ", items[i].id, items[i].name);
            char typeStr[20];
            typeToString(items[i].type, typeStr);
            printf("%s, 特征: %s, 发现地点: %s, 日期: %s\n",
                typeStr, items[i].model, items[i].location, items[i].lost_date);
            count++;
        }
    }

    if (count == 0) {
        printf("没有可认领的物品！\n");
        return;
    }

    printf("\n请输入要认领的物品ID: ");
    if (scanf("%d", &itemId) != 1) {
        printf("输入错误，请输入有效的物品ID！\n");
        while (getchar() != '\n'); // 清除输入缓冲区
        return;
    }
    getchar();  // 吸收换行符

    for (i = 0; i < itemCount; i++) {
        if (items[i].id == itemId && items[i].confirmed && items[i].claimed == 0) {
            // 记录认领信息
            items[i].claimed = 1;

            printf("请输入您的学号: ");
            if (fgets(items[i].claimant_id, 20, stdin) != NULL) {
                trimWhitespace(items[i].claimant_id);
            }

            printf("请输入您的手机号码: ");
            if (fgets(items[i].claimant_phone, 20, stdin) != NULL) {
                trimWhitespace(items[i].claimant_phone);
            }

            // 记录认领日期
            getCurrentDate(items[i].claim_date);

            printf("物品ID %d 认领成功！\n", itemId);

            // 更新文件中的物品信息
            char filename[30], fullPath[100];
            sprintf(filename, "%s.txt", items[i].lost_date);
            buildFilePath(filename, fullPath);

            FILE* file = fopen(fullPath, "wb");
            if (file != NULL) {
                for (int j = 0; j < itemCount; j++) {
                    if (strcmp(items[j].lost_date, items[i].lost_date) == 0) {
                        fwrite(&items[j], sizeof(LostItem), 1, file);
                    }
                }
                fclose(file);
            }
            return;
        }
    }

    printf("未找到ID为 %d 的可认领物品！\n", itemId);
}

// 获取当前日期
void getCurrentDate(char* date) {
    time_t now;
    struct tm* timeinfo;

    time(&now);
    timeinfo = localtime(&now);
    strftime(date, 20, "%Y-%m-%d", timeinfo);
}

// 将物品类型转换为字符串
void typeToString(int type, char* str) {
    switch (type) {
    case STORAGE:
        strcpy(str, "存储设备");
        break;
    case BOOK:
        strcpy(str, "书籍");
        break;
    case STATIONERY:
        strcpy(str, "文具");
        break;
    case OTHER:
        strcpy(str, "其他");
        break;
    default:
        strcpy(str, "未知");
    }
}

// 去除字符串中的空白字符
void trimWhitespace(char* str) {
    if (str == NULL) return;

    // 去除开头的空白字符
    int start = 0;
    while (isspace((unsigned char)str[start])) {
        start++;
    }

    // 去除结尾的空白字符
    int end = strlen(str) - 1;
    while (end >= start && isspace((unsigned char)str[end])) {
        end--;
    }

    // 移动字符串
    if (start > 0) {
        memmove(str, str + start, end - start + 1);
    }

    // 添加字符串结束符
    str[end - start + 1] = '\0';
}

// 构建文件路径
// 123123123
 