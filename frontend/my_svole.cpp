#include <iostream>
#include <memory>
#include <chrono>

// 引入 Silent VOLE 相关的头文件
#include "libOTe/Vole/Silent/SilentVoleSender.h"
#include "libOTe/Vole/Silent/SilentVoleReceiver.h"
// 引入网络库
#include "coproto/Socket/AsioSocket.h"
// 引入对齐向量
#include "cryptoTools/Common/Aligned.h" 

using namespace oc;

// 参数解析
void print_usage() {
    std::cout << "Usage: ./my_svole -r <0/1> -n <num_voles>\n"
              << "  -r 0: Receiver (Alice)\n"
              << "  -r 1: Sender (Bob)\n"
              << "  -n: Number of VOLEs (e.g. 1000000)\n";
}

void run_sender(u64 numVoles, std::string ip, int port) {
    // 1. 建立网络连接
    auto sock = coproto::asioConnect(ip + ":" + std::to_string(port), true); 
    std::cout << "[Sender] Waiting for connection on " << port << "..." << std::endl;

    // 2. 初始化 PRNG
    PRNG prng(sysRandomSeed());

    // 3. 配置 Silent VOLE Sender
    using Field = u64; 
    SilentVoleSender<Field> sender;
    
    // 【修改】改成 mLpnMultType
    sender.mLpnMultType = MultType::QuasiCyclic;

    // 配置为 SemiHonest (半诚实)
    sender.configure(numVoles, SilentSecType::SemiHonest);

    // 准备数据
    Field delta = prng.get<Field>();
    
    // 使用 AlignedUnVector
    AlignedUnVector<Field> B(numVoles);

    std::cout << "[Sender] Connected. Starting sVOLE..." << std::endl;

    // 4. 计时并运行
    auto start = std::chrono::high_resolution_clock::now();
    
    // 执行 Silent Send (参数: delta, B, prng, sock)
    coproto::sync_wait(sender.silentSend(delta, B, prng, sock));

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> duration = end - start;

    // 5. 打印结果
    u64 dataSent = sock.bytesSent();
    std::cout << "========================================" << std::endl;
    std::cout << "Role: Sender (Malicious)" << std::endl;
    std::cout << "Num VOLEs: " << numVoles << std::endl;
    std::cout << "Time: " << duration.count() << " ms" << std::endl;
    std::cout << "Comm (Sent): " << dataSent << " bytes (" << (double)dataSent/1024.0/1024.0 << " MB)" << std::endl;
    std::cout << "========================================" << std::endl;
}

void run_receiver(u64 numVoles, std::string ip, int port) {
    // 1. 建立网络连接
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    auto sock = coproto::asioConnect(ip + ":" + std::to_string(port), false); 

    // 2. 初始化
    PRNG prng(sysRandomSeed());
    using Field = u64; 
    SilentVoleReceiver<Field> receiver;

    // 【修改】改成 mLpnMultType
    receiver.mLpnMultType = MultType::QuasiCyclic;

    // 配置为 SemiHonest
    receiver.configure(numVoles, SilentSecType::SemiHonest);

    // 准备接收向量
    AlignedUnVector<Field> C(numVoles);
    AlignedUnVector<Field> A(numVoles);
    
    std::cout << "[Receiver] Connected. Starting sVOLE..." << std::endl;

    // 3. 计时并运行
    auto start = std::chrono::high_resolution_clock::now();

    // 执行 Silent Receive (参数: C, A, prng, sock)
    // 注意这里传入了 C 和 A 两个向量
    coproto::sync_wait(receiver.silentReceive(C, A, prng, sock));

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> duration = end - start;

    // 4. 打印结果
    u64 dataSent = sock.bytesSent();
    std::cout << "========================================" << std::endl;
    std::cout << "Role: Receiver (Malicious)" << std::endl;
    std::cout << "Num VOLEs: " << numVoles << std::endl;
    std::cout << "Time: " << duration.count() << " ms" << std::endl;
    std::cout << "Comm (Sent): " << dataSent << " bytes" << std::endl;
    std::cout << "========================================" << std::endl;
}

int main(int argc, char** argv) {
    u64 numVoles = 1000000; 
    int role = -1;
    std::string ip = "127.0.0.1";
    int port = 12345;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-r") {
            if (i + 1 < argc) role = std::stoi(argv[i + 1]);
        } else if (arg == "-n") {
            if (i + 1 < argc) numVoles = std::stoull(argv[i + 1]);
        }
    }

    if (role == -1) {
        print_usage();
        return 1;
    }

    try {
        if (role == 1) {
            run_sender(numVoles, ip, port);
        } else {
            run_receiver(numVoles, ip, port);
        }
    } catch (std::exception& e) {
        std::cout << "Exception: " << e.what() << std::endl;
    }

    return 0;
}