#pragma once
#include "libOTe/Tools/Pprf/RegularPprf.h"
#include "libOTe/RLVOLE/SimpleRingEncoder.h"
#include "libOTe/Tools/CoeffCtx.h"
#include "coproto/Socket/AsioSocket.h"
#include <memory>

namespace osuCrypto {

class RlVoleSender {
public:
    using Field = u64; 
    using CoeffCtx = DefaultCoeffCtx<Field>; 

    u64 mN, mT, mC; // 移除 mP
    std::vector<std::unique_ptr<RegularPprfSender<Field, CoeffCtx>>> mPprfs;
    SimpleRingEncoder mEncoder;

    // 移除参数 p
    void configure(u64 N, u64 t, u64 c) {
        mN = N; mT = t; mC = c;
        mPprfs.clear();
        mPprfs.reserve(c);
        for(u64 i = 0; i < c; ++i) {
            mPprfs.push_back(std::make_unique<RegularPprfSender<Field, CoeffCtx>>());
            mPprfs[i]->configure(N, t);
        }
        mEncoder.configure(N, c); // Encoder 也不再需要 p
    }

    task<> expand(Socket& chl, Field x0, std::vector<Field>& z0) {
        PRNG prng(sysRandomSeed());

        // --- Mock Base OT ---
        for(u64 i = 0; i < mC; ++i) {
            u64 otCount = mPprfs[i]->baseOtCount();
            BitVector choices;
            choices.resize(otCount);
            co_await chl.recv(choices);

            std::vector<std::array<block, 2>> sendOts(otCount);
            std::vector<block> recvOts(otCount);
            
            for(u64 j=0; j<otCount; ++j) {
                sendOts[j][0] = prng.get<block>();
                sendOts[j][1] = prng.get<block>();
                recvOts[j] = sendOts[j][choices[j]];
            }
            co_await chl.send(recvOts);
            mPprfs[i]->setBase(sendOts);
        }

        // --- PPRF ---
        std::vector<Field> v0_all(mC * mN);
        for(u64 i=0; i<mC; ++i) {
            typename CoeffCtx::template Vec<Field> vals(mT);
            for(u64 k=0; k<mT; ++k) vals[k] = x0;
            mPprfs[i]->setValue(vals);

            typename CoeffCtx::template Vec<Field> v0_raw;
            v0_raw.resize(mN * mT); 

            block seed = sysRandomSeed();
            co_await mPprfs[i]->expand(chl, vals, seed, v0_raw, PprfOutputFormat::ByTreeIndex, true, 1);
            
            // 折叠求和 (移除 % mP)
            std::vector<u64> sum_v0(mN, 0);
            for(u64 k = 0; k < mT; ++k) {
                for(u64 j = 0; j < mN; ++j) {
                    sum_v0[j] += v0_raw[k * mN + j]; // 自然溢出
                }
            }

            for(u64 j=0; j<mN; ++j) {
                v0_all[i*mN + j] = sum_v0[j];
            }
        }

        // --- Ring-LPN ---
        z0.resize(mN);
        mEncoder.enc(v0_all, z0);
    }
};

}