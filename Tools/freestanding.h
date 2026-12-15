#pragma once
// Minimal freestanding WASM runtime: no filesystem, threads, WASI or dynamic allocation.
extern "C" void* memset(void* v,int value,__SIZE_TYPE__ n){
    volatile unsigned char* p=(unsigned char*)v;
    for(__SIZE_TYPE__ i=0;i<n;++i)p[i]=(unsigned char)value;
    return v;
}
extern "C" void* memcpy(void* v,const void* w,__SIZE_TYPE__ n){
    volatile unsigned char* p=(unsigned char*)v;
    auto q=(const unsigned char*)w;
    for(__SIZE_TYPE__ i=0;i<n;++i)p[i]=q[i];
    return v;
}
