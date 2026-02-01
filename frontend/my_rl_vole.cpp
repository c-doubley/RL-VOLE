#include <iostream>
#include <vector>
#include <numeric>
#include <chrono>
#include <thread>

// 引入头文件
#include "libOTe/RLVOLE/RlVoleSender.h"
#include "libOTe/RLVOLE/RlVoleReceiver.h"

// 引入网络和工具库
#include "coproto/Socket/AsioSocket.h"
#include "cryptoTools/Common/Log.h"
#include "cryptoTools/Common/Timer.h"

using namespace osuCrypto;
using namespace oc;

// 验证参数
const u64 N = 16384;   // 多项式次数 (Ring Size)
const u64 t = 4;      // 噪声权重
const u64 c = 2;      // 压缩因子

void run_sender(std::string ip, int port) {
    try {
        // 1. 连接
        auto sock = coproto::asioConnect(ip + ":" + std::to_string(port), true);
        std::cout << "[Sender] Connected." << std::endl;

        // 2. 初始化 Sender
        RlVoleSender sender;
        sender.configure(N, t, c);

        // 3. 准备输入 x0
        u64 x0 = 12345; 
        std::vector<u64> z0;

        // 4. 执行协议
        std::cout << "[Sender] Starting Expand..." << std::endl;
        auto start = std::chrono::high_resolution_clock::now();
        
        coproto::sync_wait(sender.expand(sock, x0, z0));
        
        auto end = std::chrono::high_resolution_clock::now();
        std::cout << "[Sender] Expand done. Time: " 
                  << std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count() 
                  << " ms" << std::endl;

        // 5. 发送数据给 Receiver 进行校验
        std::cout << "[Sender] Sending x0 and z0 for verification..." << std::endl;
        coproto::sync_wait(sock.send(x0));
        coproto::sync_wait(sock.send(z0));

    } catch (std::exception& e) {
        std::cout << "[Sender] Error: " << e.what() << std::endl;
    }
}

void run_receiver(std::string ip, int port) {
    try {
        // 1. 连接 (等待 Sender 先启动)
        std::this_thread::sleep_for(std::chrono::milliseconds(100)); 
        auto sock = coproto::asioConnect(ip + ":" + std::to_string(port), false);
        std::cout << "[Receiver] Connected." << std::endl;

        // 2. 初始化 Receiver
        RlVoleReceiver receiver;
        receiver.configure(N, t, c);

        // 3. 准备输出变量
        std::vector<u64> x1, z1;

        // 4. 执行协议
        std::cout << "[Receiver] Starting Expand..." << std::endl;
        auto start = std::chrono::high_resolution_clock::now();

        coproto::sync_wait(receiver.expand(sock, x1, z1));

        auto end = std::chrono::high_resolution_clock::now();
        std::cout << "[Receiver] Expand done. Time: " 
                  << std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count() 
                  << " ms" << std::endl;

        // 5. 接收 Sender 的数据进行校验
        u64 x0_recv;
        std::vector<u64> z0_recv;
        
        // 预先分配缓冲区
        z0_recv.resize(N); 
        
        coproto::sync_wait(sock.recv(x0_recv));
        coproto::sync_wait(sock.recv(z0_recv));

        // 6. 验证公式: z1 = z0 + x0 * x1 (mod 2^64)
        // 变形为: z1 - z0 = x0 * x1
        std::cout << "[Test] Verifying z1 - z0 = x0 * x1 (mod 2^64) ..." << std::endl;
        
        bool pass = true;
        u64 err_count = 0;
        for(u64 i = 0; i < N; ++i) {
            // 【关键修改】: 使用 z1 - z0 (Receiver - Sender)
            u64 lhs = z1[i] - z0_recv[i];
            
            // 右边: x0 * x1
            u64 rhs = x0_recv * x1[i];

            if(lhs != rhs) {
                pass = false;
                err_count++;
                if(err_count < 5) {
                    std::cout << "Error at " << i << ": "
                              << "LHS=" << lhs << " != RHS=" << rhs << std::endl;
                }
            }
        }

        if(pass) {
            std::cout << "\n============================================\n";
            std::cout << "SUCCESS! The Ring-LPN relation holds perfectly!";
            std::cout << "\n============================================\n";
        } else {
            std::cout << "\n!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n";
            std::cout << "FAILURE! Found " << err_count << " errors.";
            std::cout << "\n!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n";
        }

    } catch (std::exception& e) {
        std::cout << "[Receiver] Error: " << e.what() << std::endl;
    }
}

int main(int argc, char** argv) {
    std::string ip = "127.0.0.1";
    int port = 12121;
    int role = -1;

    if (argc > 1) {
        std::string arg1 = argv[1];
        if (arg1 == "-r" && argc > 2) {
            role = std::stoi(argv[2]);
        }
    }

    if (role == -1) {
        auto pid = fork();
        if (pid == 0) {
            run_sender(ip, port);
            return 0;
        } else {
            run_receiver(ip, port);
            return 0;
        }
    } else if (role == 1) {
        run_sender(ip, port);
    } else {
        run_receiver(ip, port);
    }

    return 0;
}