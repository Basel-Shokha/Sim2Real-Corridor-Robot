#pragma once
#define MSG_DONTWAIT 0
inline int send(int, const void*, int n, int) { return n; }
