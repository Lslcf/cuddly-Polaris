/*===============================================
*   文件名称：灵犀_server.c
*   创 建 者：     
*   创建日期：2025年08月11日
*   描    述：
================================================*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sqlite3.h>
#include <time.h>
#define PORT 8888
#define MAX_CLIENTS 10
#define BUF_SIZE 1024

// 数据库全局变量
sqlite3 *db;
char *errmsg = NULL;
pthread_mutex_t db_mutex;  // 数据库互斥锁

// 客户端信息结构体
typedef struct Client {
    int sockfd;
    char username[32];
    struct sockaddr_in addr;
    struct Client* next;
} Client;

Client* clients = NULL;
pthread_mutex_t clients_mutex;

// 数据库初始化
void init_db() {
    pthread_mutex_init(&db_mutex, NULL);
    int ret = sqlite3_open("./chat.db", &db);
    
    // 创建用户表
    const char *sql = "CREATE TABLE IF NOT EXISTS user ("
                     "u_name TEXT PRIMARY KEY, "
                     "u_pwd TEXT, "
                     "lsc INTEGER DEFAULT 0);";
    ret = sqlite3_exec(db, sql, NULL, NULL, &errmsg);
    
    // 创建历史消息表
    sql = "CREATE TABLE IF NOT EXISTS history ("
          "id INTEGER PRIMARY KEY AUTOINCREMENT,"
          "sender TEXT,"
          "receiver TEXT,"  // "ALL" 表示群聊消息
          "message TEXT,"
          "time DATETIME DEFAULT CURRENT_TIMESTAMP);";
    sqlite3_exec(db, sql, NULL, NULL, &errmsg);
    
    // 创建离线消息表
    sql = "CREATE TABLE IF NOT EXISTS offline_msg ("
          "id INTEGER PRIMARY KEY AUTOINCREMENT,"
          "sender TEXT,"
          "receiver TEXT,"
          "message TEXT,"
          "time DATETIME DEFAULT CURRENT_TIMESTAMP);";
    sqlite3_exec(db, sql, NULL, NULL, &errmsg);
    
    // 重置所有用户登录状态
    sql = "UPDATE user SET lsc = 0;";
    sqlite3_exec(db, sql, NULL, NULL, &errmsg);
    
    if (errmsg) {
        printf("数据库初始化错误: %s\n", errmsg);
        sqlite3_free(errmsg);
    }
}

// 注册验证
int register_user(const char *name, const char *pwd) {
    pthread_mutex_lock(&db_mutex);
    char *sql = sqlite3_mprintf("INSERT INTO user (u_name, u_pwd) VALUES (%Q, %Q);", name, pwd);
    int ret = sqlite3_exec(db, sql, NULL, NULL, &errmsg);
    sqlite3_free(sql);
    pthread_mutex_unlock(&db_mutex);
    
    if (ret == SQLITE_OK) return 0;
    return -1;  // 用户名已存在
}

// 登录验证 - 登录检查
int login_user(const char *name, const char *pwd) {
    pthread_mutex_lock(&db_mutex);
    // 检查是否已登录
    char *check_sql = sqlite3_mprintf("SELECT lsc FROM user WHERE u_name=%Q;", name);
    char **result;
    int nrow, ncol;
    int ret = sqlite3_get_table(db, check_sql, &result, &nrow, &ncol, &errmsg);
    sqlite3_free(check_sql);
    if (ret != SQLITE_OK) {
        printf("查询失败: %s\n", errmsg);
        sqlite3_free(errmsg);
        pthread_mutex_unlock(&db_mutex);
        return -1;
    }
    
    // 检查是否已登录
    if (nrow > 0 && atoi(result[1]) == 1) {
        sqlite3_free_table(result);
        pthread_mutex_unlock(&db_mutex);
        return -2;  // 账号已登录
    }
    
    // 验证账号密码
    char *sql = sqlite3_mprintf("SELECT * FROM user WHERE u_name=%Q AND u_pwd=%Q;", name, pwd);
    ret = sqlite3_get_table(db, sql, &result, &nrow, &ncol, &errmsg);
    sqlite3_free(sql);
    
    if (ret != SQLITE_OK) {
        printf("查询失败: %s\n", errmsg);
        sqlite3_free(errmsg);
        pthread_mutex_unlock(&db_mutex);
        return -1;
    }
    
    int success = (nrow > 0) ? 0 : -1;
    if (success == 0) {
        // 更新在线状态
        sql = sqlite3_mprintf("UPDATE user SET lsc=1 WHERE u_name=%Q;", name);
        sqlite3_exec(db, sql, NULL, NULL, &errmsg);
        sqlite3_free(sql);
    }
    
    sqlite3_free_table(result);
    pthread_mutex_unlock(&db_mutex);
    return success;
}

// 更新离线状态
void logout_user(const char *name) {
    pthread_mutex_lock(&db_mutex);
    char *sql = sqlite3_mprintf("UPDATE user SET lsc=0 WHERE u_name=%Q;", name);
    sqlite3_exec(db, sql, NULL, NULL, &errmsg);
    sqlite3_free(sql);
    pthread_mutex_unlock(&db_mutex);
}

// 获取在线用户列表
void get_online_users(char *buf) {
    pthread_mutex_lock(&clients_mutex);
    Client *curr = clients;
    buf[0] = '\0';
    int count = 0;
    while (curr) {
        if (count > 0) {
            strcat(buf, ", ");
        }
        strcat(buf, curr->username);
        curr = curr->next;
        count++;
    }
    pthread_mutex_unlock(&clients_mutex);
    
    if (count == 0) {
        strcpy(buf, "当前没有其他在线用户");
    }
}

// 添加客户端到链表
void add_client(Client* new_client) {
    pthread_mutex_lock(&clients_mutex);
    new_client->next = clients;
    clients = new_client;
    pthread_mutex_unlock(&clients_mutex);
}

// 从链表移除客户端
void remove_client(int sockfd, const char *username) {
    pthread_mutex_lock(&clients_mutex);
    Client *prev = NULL, *curr = clients;
    while (curr) {
        if (curr->sockfd == sockfd) {
            if (prev) prev->next = curr->next;
            else clients = curr->next;
            free(curr);
            break;
        }
        prev = curr;
        curr = curr->next;
    }
    pthread_mutex_unlock(&clients_mutex);
    
    // 更新离线状态
    if (username != NULL) {
        logout_user(username);
    }
}

// 根据用户名查找socket
int find_client_sock(const char* username) {
    pthread_mutex_lock(&clients_mutex);
    Client* curr = clients;
    while (curr) {
        if (strcmp(curr->username, username) == 0) {
            pthread_mutex_unlock(&clients_mutex);
            return curr->sockfd;
        }
        curr = curr->next;
    }
    pthread_mutex_unlock(&clients_mutex);
    return -1;
}

// 广播消息（排除发送者）
void broadcast_msg(const char* msg, int sender_sock) {
    pthread_mutex_lock(&clients_mutex);
    Client* curr = clients;
    while (curr) {
        if (curr->sockfd != sender_sock) {
            send(curr->sockfd, msg, strlen(msg), 0);
        }
        curr = curr->next;
    }
    pthread_mutex_unlock(&clients_mutex);
}

// 存储消息到历史记录
void save_history(const char *sender, const char *receiver, const char *message) {
    pthread_mutex_lock(&db_mutex);
    char *sql = sqlite3_mprintf("INSERT INTO history (sender, receiver, message) "
                               "VALUES (%Q, %Q, %Q);", 
                               sender, receiver, message);
    sqlite3_exec(db, sql, NULL, NULL, &errmsg);
    sqlite3_free(sql);
    pthread_mutex_unlock(&db_mutex);
}

// 存储离线消息
void save_offline_msg(const char *sender, const char *receiver, const char *message) {
    pthread_mutex_lock(&db_mutex);
    char *sql = sqlite3_mprintf("INSERT INTO offline_msg (sender, receiver, message) "
                               "VALUES (%Q, %Q, %Q);", 
                               sender, receiver, message);
    sqlite3_exec(db, sql, NULL, NULL, &errmsg);
    sqlite3_free(sql);
    pthread_mutex_unlock(&db_mutex);
}

// 获取离线消息
void get_offline_msg(const char *username, int sockfd) {
    pthread_mutex_lock(&db_mutex);
    char *sql = sqlite3_mprintf("SELECT sender, message FROM offline_msg WHERE receiver=%Q;", username);
    char **result;
    int nrow, ncol;
    int ret = sqlite3_get_table(db, sql, &result, &nrow, &ncol, &errmsg);
    sqlite3_free(sql);
    
    if (ret == SQLITE_OK && nrow > 0) {
        for (int i = 1; i <= nrow; i++) {
            char *sender = result[i * ncol];
            char *message = result[i * ncol + 1];
            char msg[BUF_SIZE];
            snprintf(msg, BUF_SIZE, "[离线消息][%s]: %s", sender, message);
            send(sockfd, msg, strlen(msg), 0);
        }
        
        // 删除已发送的离线消息
        sql = sqlite3_mprintf("DELETE FROM offline_msg WHERE receiver=%Q;", username);
        sqlite3_exec(db, sql, NULL, NULL, &errmsg);
        sqlite3_free(sql);
    }
    
    sqlite3_free_table(result);
    pthread_mutex_unlock(&db_mutex);
}

// 获取历史消息
void get_history_msg(const char *username, int sockfd) {
    pthread_mutex_lock(&db_mutex);
    char *sql = sqlite3_mprintf("SELECT sender, receiver, message, time FROM history "
                               "WHERE sender=%Q OR receiver=%Q OR receiver='ALL' "
                               "ORDER BY time DESC LIMIT 20;", 
                               username, username);
    char **result;
    int nrow, ncol;
    int ret = sqlite3_get_table(db, sql, &result, &nrow, &ncol, &errmsg);
    sqlite3_free(sql);
    
    if (ret == SQLITE_OK && nrow > 0) {
        send(sockfd, "=== 最近20条历史消息 ===\n", 30, 0);
        for (int i = 1; i <= nrow; i++) {
            char *sender = result[i * ncol];
            char *receiver = result[i * ncol + 1];
            char *message = result[i * ncol + 2];
            char *time = result[i * ncol + 3];
            
            char msg[BUF_SIZE];
            if (strcmp(receiver, "ALL") == 0) {
                snprintf(msg, BUF_SIZE, "[群聊][%s][%s]: %s\n", time, sender, message);
                
            } else {
                snprintf(msg, BUF_SIZE, "[私聊][%s][%s->%s]: %s\n", time, sender, receiver, message);
                
            }
            send(sockfd, msg, strlen(msg), 0);
        }
        send(sockfd, "=== 历史消息结束 ===\n", 26, 0);
    } else {
        send(sockfd, "没有历史消息\n", 18, 0);
    }
    
    sqlite3_free_table(result);
    pthread_mutex_unlock(&db_mutex);
}

// 客户端处理线程
void* handle_client(void* arg) {
    int client_sock = *(int*)arg;
    free(arg);
    char buf[BUF_SIZE], username[32] = {0}, pwd[32] = {0};
    int ret;
    
    // 获取客户端地址信息
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);
    getpeername(client_sock, (struct sockaddr*)&client_addr, &addr_len);
    printf("新客户端连接: %s:%d\n", 
           inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
    
    // 1. 登录/注册循环
    int logged_in = 0;
    while (!logged_in) {
        // 发送选择提示
        char menu[] =  "\n|===============================|\n"
                  "|        (0o0)灵犀妙语(0o0)     |\n"
                  "|*******************************|\n"
                  "|        >> 功能菜单 <<         |\n"
                  "|        >> 1.登录 <<           |\n"
                  "|          2.注册               |\n"
                  "|          ESC(退出)            |\n"
                  "|===============================|\n"
                  "请选择:";
        send(client_sock, menu, strlen(menu), 0);
        
        // 接收用户选择
        memset(buf, 0, BUF_SIZE);
        int n = recv(client_sock, buf, BUF_SIZE, 0);
        if (n <= 0) {
            close(client_sock);
            return NULL;
        }
        buf[n] = '\0';  // 确保字符串终止
        
        // 检查退出指令
        if (strcmp(buf, "ESC") == 0) {
            send(client_sock, "已退出登录", 12, 0);
            close(client_sock);
            return NULL;
        }
        
        // 注册流程
        if (buf[0] == '2') {
            // 获取用户名
            send(client_sock, "请输入用户名(ESC返回):", 30, 0);
            n = recv(client_sock, username, 32, 0);
            if (n <= 0) break;
            username[n] = '\0';
            
            if (strcmp(username, "ESC") == 0) continue;
            
            // 获取密码
            send(client_sock, "请输入密码(ESC返回):", 30, 0);
            n = recv(client_sock, pwd, 32, 0);
            if (n <= 0) break;
            pwd[n] = '\0';
            
            if (strcmp(pwd, "ESC") == 0) continue;
            
            // 注册用户
            ret = register_user(username, pwd);
            if (ret == 0) {
                send(client_sock, "注册成功！", 13, 0);
                sleep(1);
            } else {
                send(client_sock, "注册失败: 用户名已存在", 31, 0);
                sleep(2);
                continue;
            }
        } 
        // 登录流程
        else if (buf[0] == '1') {
            // 获取用户名
            send(client_sock, "请输入用户名(ESC返回):", 30, 0);
            n = recv(client_sock, username, 32, 0);
            if (n <= 0) break;
            username[n] = '\0';
            
            if (strcmp(username, "ESC") == 0) continue;
            
            // 获取密码
            send(client_sock, "请输入密码(ESC返回):", 30, 0);
            n = recv(client_sock, pwd, 32, 0);
            if (n <= 0) break;
            pwd[n] = '\0';
            
            if (strcmp(pwd, "ESC") == 0) continue;
            
            // 验证登录
            ret = login_user(username, pwd);
            if (ret == 0) {
                logged_in = 1;
                send(client_sock, "登录成功！", 12, 0);
            } else if (ret == -2) {
                send(client_sock, "登录失败: 该账号已在其他地方登录\n", 47, 0);             sleep(2.1);
                continue;
            } else {
                send(client_sock, "登录失败: 账号或密码错误", 35, 0);
                sleep(2.1);
                continue;
            }
        }
        else {
            send(client_sock, "无效选择，请重新输入", 28, 0);
            sleep(1);
        }
    }
    
    if (!logged_in) {
        close(client_sock);
        return NULL;
    }
    
    // 2. 登录成功，加入在线列表
    Client* new_client = malloc(sizeof(Client));
    new_client->sockfd = client_sock;
    strcpy(new_client->username, username);
    add_client(new_client);
    
    // 3. 广播上线通知
    char online_msg[BUF_SIZE];
    snprintf(online_msg, BUF_SIZE, " 用户 %s 上线了", username);
    broadcast_msg(online_msg, client_sock);
    //save_history("系统", "ALL", online_msg);
    
    // 4. 发送离线消息
    get_offline_msg(username, client_sock);
    
    // 5. 立即发送在线用户列表给新用户
    char users_list[BUF_SIZE];
    get_online_users(users_list);
    char list_msg[BUF_SIZE];
    snprintf(list_msg, BUF_SIZE, "系统: 当前在线用户: %s", users_list);
    send(client_sock, list_msg, strlen(list_msg), 0);
    
    // 6. 发送功能菜单
    char menu[] = "\n|===============================|\n"
                  "|        (0o0)灵犀妙语(0o0)     |\n"
                  "|*******************************|\n"
                  "|        >> 功能菜单 <<         |\n"
                  "|    >> 私聊 (输入用户名) <<    |\n"
                  "|       Q. 进入群聊模式         |\n"
                  "|       H. 查看历史消息         |\n"
                  "|       ESC. 返回主菜单         |\n"
                  "|===============================|\n"
                  "请选择:";
    send(client_sock, menu, strlen(menu), 0);
    
    // 7. 状态变量
    char target_user[32] = {0};    // 当前聊天对象
    int group_chat_mode = 0;       // 群聊模式标志
    
    // 8. 消息处理循环
    while (1) {
        memset(buf, 0, BUF_SIZE);
        int n = recv(client_sock, buf, BUF_SIZE, 0);
        if (n <= 0) {
            printf("用户 %s 异常断开\n", username);
            char offline_msg[BUF_SIZE];
            snprintf(offline_msg, BUF_SIZE, " 用户 %s 下线了", username);
            broadcast_msg(offline_msg, client_sock);
            save_history("系统", "ALL", offline_msg);
            remove_client(client_sock, username);
            close(client_sock);
            break;
        }
        buf[n] = '\0';  // 确保字符串终止
        
        // 处理功能菜单选择
        if (buf[0] == 'H' || buf[0] == 'h') {
            get_history_msg(username, client_sock);
            send(client_sock, menu, strlen(menu), 0);
            continue;
        }
        else if (buf[0] == 'Q' || buf[0] == 'q') {
            group_chat_mode = 1;
            target_user[0] = '\0';
            send(client_sock, "已进入群聊模式(ESC退出)", 31, 0);
            continue;
        }
        else if (strcmp(buf, "ESC") == 0) {
            group_chat_mode = 0;
            target_user[0] = '\0';
            // 发送在线用户列表
            char users[BUF_SIZE];
            get_online_users(users);
            char user_list_msg[BUF_SIZE];
            snprintf(user_list_msg, BUF_SIZE, "系统: 当前在线用户: %s", users);
            send(client_sock, user_list_msg, strlen(user_list_msg), 0);
            send(client_sock, menu, strlen(menu), 0);
            target_user[0] = '\0';  // 重置聊天对象
            continue;
        }
        
        // 处理群聊消息
        if (group_chat_mode) {
            char msg[BUF_SIZE];
            snprintf(msg, BUF_SIZE, "[群聊][%s]: %s", username, buf);
            // 广播给所有人（包括自己）
            pthread_mutex_lock(&clients_mutex);
            Client* curr = clients;
            while (curr) {
                send(curr->sockfd, msg, strlen(msg), 0);
                curr = curr->next;
            }
            pthread_mutex_unlock(&clients_mutex);
            save_history(username, "ALL", buf);
            continue;
        }
        
        // 首次私聊需选择对象
        if (target_user[0] == '\0') {
            strncpy(target_user, buf, 31);
            char confirm_msg[BUF_SIZE];
            snprintf(confirm_msg, BUF_SIZE, "系统: 已选择 %s, 开始聊天 (输入ESC重选)", target_user);
            send(client_sock, confirm_msg, strlen(confirm_msg), 0);
            continue;
        }
        
        // 发送私聊消息
        int target_sock = find_client_sock(target_user);
        if (target_sock != -1) {
            char msg[BUF_SIZE];
            snprintf(msg, BUF_SIZE, "[私聊][%s]: %s", username, buf);
            send(target_sock, msg, strlen(msg), 0);
            save_history(username, target_user, buf);
        } else {
            // 目标用户不在线，存储为离线消息
            save_offline_msg(username, target_user, buf);
            send(client_sock, "系统: 目标用户不在线，消息已保存", 36, 0);
            target_user[0] = '\0';  // 重置目标
        }
    }
    
    return NULL;
}

int main() {
    init_db();  // 初始化数据库
    
    int server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) {
        perror("socket创建失败");
        exit(1);
    }
    // 设置端口复用
    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    struct sockaddr_in server_addr = {
        .sin_family = AF_INET,
        .sin_port = htons(PORT),
        .sin_addr.s_addr = INADDR_ANY
    };
    if (bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr))) {
        perror("bind失败");
        exit(1);
    }
    
    if (listen(server_sock, MAX_CLIENTS)) {
        perror("listen失败");
        exit(1);
    }
    pthread_mutex_init(&clients_mutex, NULL);
    printf("服务器启动成功，监听端口 %d...\n", PORT);
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t len = sizeof(client_addr);
        int* client_sock = malloc(sizeof(int));
        *client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &len);
        if (*client_sock < 0) {
            perror("accept失败");
            free(client_sock);
            continue;
        }
        pthread_t tid;
        pthread_create(&tid, NULL, handle_client, client_sock);
        pthread_detach(tid);
    }
    close(server_sock);
    sqlite3_close(db);
    pthread_mutex_destroy(&clients_mutex);
    pthread_mutex_destroy(&db_mutex);
    return 0;
}
