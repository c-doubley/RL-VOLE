#pragma once
#include "cryptoTools/Common/Defines.h"
#include "cryptoTools/Common/Aligned.h"
#include "cryptoTools/Crypto/PRNG.h"
#include <vector>

namespace osuCrypto {

// 简单的 Ring-LPN 编码器 (Ring Z_{2^64}[X] / (X^N + 1))
class SimpleRingEncoder {
public:
    u64 mN;
    // std::vector<std::vector<u64>> mA; // 之前是二维
    // 为了性能和简化，我们把 mA 展平或者保持原样。这里保持原样。
    std::vector<std::vector<u64>> mA; 

    // 配置: N=多项式次数, c=压缩因子. (移除 p)
    void configure(u64 N, u64 c) {
        mN = N;
        mA.resize(c);
        
        PRNG prng(block(0, 0)); 
        for(u64 k=0; k<c; ++k) {
            mA[k].resize(N);
            for(u64 i=0; i<N; ++i) {
                mA[k][i] = prng.get<u64>(); // 全范围随机数
            }
        }
    }

    // 计算 output = \sum (input_k * a_k)
    // 这里的运算全部是 u64 自然溢出 (mod 2^64)
    void enc(const std::vector<u64>& input, std::vector<u64>& output) {
        if (input.size() != mA.size() * mN) 
            throw std::runtime_error("Input size mismatch");
        
        output.assign(mN, 0); 
        std::vector<u64> temp(mN);

        for (u64 k = 0; k < mA.size(); ++k) {
            const u64* input_k = &input[k * mN];
            
            // temp = input_k * mA[k]
            std::fill(temp.begin(), temp.end(), 0);
            
            for (u64 i = 0; i < mN; ++i) { 
                if (mA[k][i] == 0) continue; 
                
                for (u64 j = 0; j < mN; ++j) { 
                    u64 prod = mA[k][i] * input_k[j]; // 自然溢出
                    u64 exp = i + j;

                    if (exp < mN) {
                        temp[exp] += prod;
                    } else {
                        // X^N = -1.  所以 X^(N+d) = -X^d
                        exp -= mN;
                        temp[exp] -= prod; // 减法自然溢出
                    }
                }
            }

            // 累加到最终结果
            for(u64 i=0; i<mN; ++i) {
                output[i] += temp[i];
            }
        }
    }
};

}