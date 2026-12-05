// Batch-timed cancel latency for sarihammad/limit-order-book (resting buys only; avoids the sell-aggressor bug).
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <memory>
#include <random>
#include <vector>
#include "../include/matching_engine.h"
using namespace lob;
int main(){
  const size_t N=50'000; std::vector<double> r;
  for(int k=0;k<7;++k){
    auto e=std::make_unique<MatchingEngine>(); std::mt19937_64 g(12345+k);
    std::uniform_int_distribution<Price> pd(10000,11000); std::uniform_int_distribution<Quantity> qd(1,1000);
    std::vector<OrderId> ids; ids.reserve(N);
    for(size_t i=0;i<N;++i) ids.push_back(e->submit_order(1,Side::BUY,pd(g),qd(g)));
    std::shuffle(ids.begin(),ids.end(),g);
    auto t0=std::chrono::steady_clock::now(); size_t ok=0;
    for(auto id:ids) ok+=e->cancel_order(id);
    r.push_back(std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t0).count()/N);
    if(ok!=N) std::printf("cancel failures: %zu\n",N-ok);
  }
  std::sort(r.begin(),r.end()); std::printf("LOB cancel: %.1f ns/op mean (median of 7 runs, %zu random cancels over 1,001 levels)\n",r[3],N);
}
