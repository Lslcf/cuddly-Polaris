/*===============================================
*   文件名称：妙语_client.c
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

#define SERVER_IP "127.0.0.1"
#define PORT 8888
#define BUF_SIZE 1024

int sockfd;
char current_target[32] = {0};  // 当前聊天对象
int group_chat_mode = 0;        // 群聊模式标志

// 清屏函数
void clear_screen() {
    system("clear");  // Linux系统使用clear
}

// 接收消息线程
void* recv_msg(void* arg) {
    char buf[BUF_SIZE];
    while (1) {
        memset(buf, 0, BUF_SIZE);
        int n = recv(sockfd, buf, BUF_SIZE, 0);
        if (n <= 0) {
            clear_screen();
            printf("\n与服务器断开连接\n");
            close(sockfd);
            exit(0);
        }
        buf[n] = '\0';  // 确保字符串终止
        
        // 检查是否是菜单或系统消息
        if (strstr(buf, "功能菜单") != NULL || 
            strstr(buf, "系统:") != NULL ||
            strstr(buf, "请选择:") != NULL) {
            clear_screen();
        }
        
        printf("\n%s\n", buf);
        
        // 根据状态显示不同提示
        if (group_chat_mode) {
            printf("群聊模式 (ESC退出): ");
        }
        else if (current_target[0] != '\0') {
            printf("发送消息(ESC重选): ");
        } else {
            printf("> ");  // 菜单选择提示
        }
        fflush(stdout);
    }
    return NULL;
}

int main() {
    clear_screen();  // 启动时清屏
    printf("正在连接服务器...\n");
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    
    struct sockaddr_in server_addr = {
        .sin_family = AF_INET,
        .sin_port = htons(PORT),
        .sin_addr.s_addr = inet_addr(SERVER_IP)
    };
    
    if (connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr))) {
        perror("连接服务器失败");
        exit(1);
    }
    
    clear_screen();
    printf("已连接到服务器\n");
    
    char buf[BUF_SIZE];
    int logged_in = 0;
    
    // 登录/注册循环
    while (!logged_in) {
        clear_screen();
        memset(buf, 0, BUF_SIZE);
        int n = recv(sockfd, buf, BUF_SIZE, 0);
        if (n <= 0) {
            clear_screen();
            printf("服务器连接异常\n");
            close(sockfd);
            return 1;
        }
        buf[n] = '\0';
        
        // 收到菜单时清屏
        if (strstr(buf, "请选择:") != NULL) {
            clear_screen();
        }
        
        printf("%s\n", buf);
        
        // 获取用户输入
        printf("> ");
        fflush(stdout);
        
        if (fgets(buf, BUF_SIZE, stdin) == NULL) {
            continue;
        }
        buf[strcspn(buf, "\n")] = '\0';  // 去除换行符
        
        // 发送选择
        send(sockfd, buf, strlen(buf), 0);
        
        // 处理退出指令
        if (strcmp(buf, "ESC") == 0) {
            clear_screen();
            printf("退出登录\n");
            close(sockfd);
            return 0;
        }
        
        // 注册流程
        if (buf[0] == '2') {
            // 用户名
            n = recv(sockfd, buf, BUF_SIZE, 0);
            if (n <= 0) break;
            buf[n] = '\0';
            printf("%s\n> ", buf);
            
            if (fgets(buf, BUF_SIZE, stdin) == NULL) continue;
            buf[strcspn(buf, "\n")] = '\0';
            send(sockfd, buf, strlen(buf), 0);
            
            if (strcmp(buf, "ESC") == 0) continue;
            
            // 密码
            n = recv(sockfd, buf, BUF_SIZE, 0);
            if (n <= 0) break;
            buf[n] = '\0';
            printf("%s\n> ", buf);
            
            if (fgets(buf, BUF_SIZE, stdin) == NULL) continue;
            buf[strcspn(buf, "\n")] = '\0';
            send(sockfd, buf, strlen(buf), 0);
            
            if (strcmp(buf, "ESC") == 0) continue;
            
            // 注册结果
            n = recv(sockfd, buf, BUF_SIZE, 0);
            if (n <= 0) break;
                buf[n] = '\0';
                printf("%s\n", buf);
                sleep(2);
            if(strstr(buf,"失败")!=NULL) continue;
        } 
        // 登录流程
        else if (buf[0] == '1') {
            // 用户名
            n = recv(sockfd, buf, BUF_SIZE, 0);
            if (n <= 0) break;
            buf[n] = '\0';
            printf("%s\n> ", buf);
            
            if (fgets(buf, BUF_SIZE, stdin) == NULL) continue;
            buf[strcspn(buf, "\n")] = '\0';
            send(sockfd, buf, strlen(buf), 0);
            
            if (strcmp(buf, "ESC") == 0) continue;
            
            // 密码
            n = recv(sockfd, buf, BUF_SIZE, 0);
            if (n <= 0) break;
            buf[n] = '\0';
            printf("%s\n> ", buf);
            
            if (fgets(buf, BUF_SIZE, stdin) == NULL) continue;
            buf[strcspn(buf, "\n")] = '\0';
            send(sockfd, buf, strlen(buf), 0);
            
            if (strcmp(buf, "ESC") == 0) continue;
            
            // 登录结果
            n = recv(sockfd, buf, BUF_SIZE, 0);
            if (n <= 0) break;
                buf[n] = '\0';
                printf("%s\n", buf);
                sleep(2);
            if(strstr(buf,"失败")!=NULL) continue;
                
            if (strstr(buf, "成功") != NULL) {
                logged_in = 1;
                clear_screen();  // 登录成功后清屏
            }
        }
    }
    
    if (!logged_in) {
        close(sockfd);
        return 0;
    }
    
    // 启动接收线程
    pthread_t tid;
    pthread_create(&tid, NULL, recv_msg, NULL);
    pthread_detach(tid);
    
    // 主循环处理用户输入
    while (1) {
        // 显示初始提示
        if (!group_chat_mode && current_target[0] == '\0') {
            printf("> ");
            fflush(stdout);
        }
        
        if (fgets(buf, BUF_SIZE, stdin) == NULL) {
            continue;
        }
        buf[strcspn(buf, "\n")] = '\0';  // 去除换行符
        
        // 处理群聊退出
        if (group_chat_mode && strcmp(buf, "ESC") == 0) {
            send(sockfd, "ESC", 3, 0);
            group_chat_mode = 0;
            current_target[0] = '\0';
            continue;
        }
        
        // 处理功能选择
        if (!group_chat_mode && current_target[0] == '\0') {
            if (buf[0] == 'H' || buf[0] == 'h') {
                send(sockfd, "H", 1, 0);
                continue;
            }
            else if (buf[0] == 'Q' || buf[0] == 'q') {
                send(sockfd, "Q", 1, 0);
                group_chat_mode = 1;
                printf("群聊模式 (ESC退出): ");
                fflush(stdout);
                continue;
            }
        }
        
        // 处理重选指令
        if (strcmp(buf, "ESC") == 0 && current_target[0] != '\0') {
            send(sockfd, "ESC", 3, 0);
            current_target[0] = '\0';
            continue;
        }
        
        // 发送消息
        send(sockfd, buf, strlen(buf), 0);
        
        // 如果是首次选择对象
        if (!group_chat_mode && current_target[0] == '\0') {
            strncpy(current_target, buf, 31);
            printf("发送消息(ESC重选): ");
            fflush(stdout);
        }
    }
    
    close(sockfd);
    return 0;
}
