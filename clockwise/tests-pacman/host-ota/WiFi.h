#pragma once
#include <algorithm>
#include <vector>
class WiFiClient {
 public:
  std::vector<uint8_t> bytes;
  size_t cursor=0;
  explicit WiFiClient(std::vector<uint8_t> b):bytes(std::move(b)){}
  bool connected()const{return cursor<bytes.size();}
  int available()const{return std::min<size_t>(137,bytes.size()-cursor);}
  int read(uint8_t* out,size_t n){
    n=std::min(n,bytes.size()-cursor);
    std::copy_n(bytes.data()+cursor,n,out);cursor+=n;return n;
  }
};
