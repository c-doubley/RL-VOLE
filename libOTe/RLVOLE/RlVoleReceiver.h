#pragma once
#include "libOTe/Tools/Pprf/RegularPprf.h"
#include "libOTe/RLVOLE/SimpleRingEncoder.h"
#include <memory>

namespace osuCrypto {

class RlVoleReceiver {
public:
    using Field = u64;
    using CoeffCtx = DefaultCoeffCtx<Field>;

    u64 mN, mT, mC; // 移除 mP
    std::vector<std::unique_ptr<RegularPprfReceiver<Field, CoeffCtx>>> mPprfs;
    SimpleRingEncoder mEncoder;

    // 移除参数 p
    void configure(u64 N, u64 t, u64 c) {
        mN = N; mT = t; mC = c;
        mPprfs.clear();
        mPprfs.reserve(c);
        for(u64 i = 0; i < c; ++i) {
            mPprfs.push_back(std::make_unique<RegularPprfReceiver<Field, CoeffCtx>>());
            mPprfs[i]->configure(N, t);
        }
        mEncoder.configure(N, c);
    }

    task<> expand(Socket& chl, std::vector<Field>& x1, std::vector<Field>& z1) {
        PRNG prng(sysRandomSeed());
        std::vector<Field> v1_all(mC * mN);
        std::vector<Field> e_all(mC * mN, 0); 
        std::vector<std::vector<u64>> savedPoints(mC); 

        // --- Mock Base OT ---
        for(u64 i = 0; i < mC; ++i) {
            auto choices = mPprfs[i]->sampleChoiceBits(prng);
            mPprfs[i]->setChoiceBits(choices);
            co_await chl.send(choices);

            u64 otCount = mPprfs[i]->baseOtCount();
            std::vector<block> baseOts(otCount);
            co_await chl.recv(baseOts);
            mPprfs[i]->setBase(baseOts);

            savedPoints[i] = mPprfs[i]->getPoints(PprfOutputFormat::ByLeafIndex);
        }

        // --- PPRF ---
        for(u64 i=0; i<mC; ++i) {
            for(u64 p : savedPoints[i]) {
                if(p < mN) {
                    e_all[i*mN + p] += 1; // 移除 % mP
                }
            }

            typename CoeffCtx::template Vec<Field> v1_raw;
            v1_raw.resize(mN * mT);

            co_await mPprfs[i]->expand(chl, v1_raw, PprfOutputFormat::ByTreeIndex, true, 1);
            
            // 折叠求和 (移除 % mP)
            std::vector<u64> sum_v1(mN, 0);
            for(u64 k = 0; k < mT; ++k) {
                for(u64 j = 0; j < mN; ++j) {
                    sum_v1[j] += v1_raw[k * mN + j]; // 自然溢出
                }
            }

            for(u64 j=0; j<mN; ++j) {
                v1_all[i*mN + j] = sum_v1[j];
            }
        }

        // --- Ring-LPN ---
        x1.resize(mN);
        mEncoder.enc(e_all, x1);

        z1.resize(mN);
        mEncoder.enc(v1_all, z1);
    }
};

}