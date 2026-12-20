#include "CWOta.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
uint32_t nowMs=0;
std::vector<uint8_t> fakeFlash;
unsigned begins=0,writes=0,aborts=0,completes=0,bootSelections=0,injectFailureAt=0;
bool pendingTrial=false;
void fresh(){
  nowMs=begins=writes=aborts=completes=bootSelections=injectFailureAt=0;
  cwota::bootScheduled().store(false);
  pendingTrial=false;
}
int main(int argc,char** argv){
 assert(argc==2);
 std::ifstream in(argv[1],std::ios::binary);
 const std::vector<uint8_t> valid((std::istreambuf_iterator<char>(in)),{});
 assert(valid.size()>8192);
 const auto length=uint32_t(valid.size());
 auto feed=[&](std::vector<uint8_t> image,cwota::TransferProgress& p){
   WiFiClient wifi(std::move(image));return cwota::receive(wifi,length,&p);
 };
 {
   fresh();auto bad=valid;bad[46]^=0x01;
   cwota::TransferProgress p;
   assert(feed(bad,p)==cwota::Result::Invalid&&begins==0&&bootSelections==0);
 }
 {
   fresh();auto shortImage=valid;shortImage.resize(6500);
   cwota::TransferProgress p;
   assert(feed(shortImage,p)==cwota::Result::Transport&&writes==1&&aborts==1&&bootSelections==0);
   assert(p.written.load()==4096);
 }
 {
   fresh();auto bad=valid;bad.back()^=0x80;
   cwota::TransferProgress p;
   assert(feed(bad,p)==cwota::Result::Invalid&&aborts==1&&bootSelections==0);
 }
 {
   fresh();injectFailureAt=2;cwota::TransferProgress p;
   assert(feed(valid,p)==cwota::Result::Storage&&aborts==1&&bootSelections==0);
 }
 {
   fresh();pendingTrial=true;cwota::TransferProgress p;
   assert(feed(valid,p)==cwota::Result::Pending&&begins==0&&bootSelections==0);
 }
 {
   fresh();cwota::WriterGuard lock;cwota::TransferProgress p;
   assert(feed(valid,p)==cwota::Result::Pending&&begins==0&&bootSelections==0);
 }
 {
   fresh();cwota::TransferProgress p;
   assert(feed(valid,p)==cwota::Result::Success&&completes==1&&bootSelections==1);
   assert(p.phase.load()==cwota::Phase::Verify&&p.target.load()==13&&p.written.load()==p.total.load());
   assert(fakeFlash.size()==p.total.load());
   const size_t start=46+(unsigned(valid[44])|(unsigned(valid[45])<<8));
   assert(std::equal(fakeFlash.begin(),fakeFlash.end(),valid.begin()+start));
 }
 std::puts("Récepteur OTA : signature contrôlée, écriture séquentielle, octets confirmés, image corrompue, rupture, panne d’écriture, collision, validation en attente et activation du bon paquet.");
}
