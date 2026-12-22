#include <assert.h>
#include <arpa/inet.h>
#include <linux/xfrm.h>
#include <netlink/xfrm/sa.h>
#include <netlink/socket.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
typedef uint8_t u8;
typedef uint32_t u32;
typedef uint64_t u64;
typedef struct { u64 bytes, packets; } vlib_counter_t;
typedef struct {int version; union {struct{u32 as_u32;} ip4; struct{u32 as_u32[4];} ip6;} ip;} addr_t;
typedef struct {u32 spi,protocol;struct{addr_t t_dst,t_src;} tunnel;} ipsec_sa_t;
typedef u32 ip6_address_t[4];
#define CLIB_PACKED(x) x __attribute__((packed))
#define NL_XFRM_WARN(...) ((void)id)
#define clib_memset memset
#define clib_memcpy_fast memcpy
#define clib_host_to_net_u32 htonl
#define IPSEC_PROTOCOL_ESP 1
#define AF_IP4 0
static struct {struct nl_sock *sk_xfrm;} sockinfo,*nm=&sockinfo;
static u32 g_seq, sends;
static int fd;
static int send_nl_msg(struct nlmsghdr *h, int unused,int type){
  struct nlmsghdr hdr;
  memcpy(&hdr,h,sizeof(hdr));
  assert(hdr.nlmsg_type==XFRM_MSG_NEWAE);
  assert(send(fd,h,hdr.nlmsg_len,0)==hdr.nlmsg_len);
  sends++;
  return 1;
}
#include CODE
static struct xfrm_lifetime_cur read_sa(sa_life_limits_t *out){
  struct {struct nlmsghdr h; struct xfrm_usersa_id id;} req={0};
  req.h.nlmsg_len=sizeof req; req.h.nlmsg_type=XFRM_MSG_GETSA;
  req.h.nlmsg_flags=NLM_F_REQUEST;req.h.nlmsg_seq=++g_seq;
  req.id.family=AF_INET;req.id.spi=htonl(4097);req.id.proto=IPPROTO_ESP;
  req.id.daddr.a4=inet_addr("192.0.2.2");
  assert(send(fd,&req,sizeof req,0)==sizeof req);
  u64 buf[1024];
  int n=recv(fd,buf,sizeof buf,0);
  struct nlmsghdr *h=(void*)buf;
  assert(n>0 && h->nlmsg_type==XFRM_MSG_NEWSA && h->nlmsg_seq==g_seq);
  struct xfrm_usersa_info *info=NLMSG_DATA(h);
  if(out){
    struct xfrmnl_sa *sa=NULL;
    assert(xfrmnl_sa_parse(h,&sa)==0);
    *out=import_sa(sa);
    xfrmnl_sa_put(sa);
  }
  return info->curlft;
}
int main(void){
  setbuf(stdout,NULL);
  nm->sk_xfrm=nl_socket_alloc();
  assert(nl_connect(nm->sk_xfrm,NETLINK_XFRM)==0);
  fd=nl_socket_get_fd(nm->sk_xfrm);
  ipsec_sa_t sa={.spi=4097,.protocol=IPSEC_PROTOCOL_ESP};
  sa.tunnel.t_dst.ip.ip4.as_u32=inet_addr("192.0.2.2");
  sa.tunnel.t_src.ip.ip4.as_u32=inet_addr("192.0.2.1");
  sa_life_limits_t life;
  struct xfrm_lifetime_cur init=read_sa(&life);
  assert(init.add_time && !init.use_time);
  vlib_counter_t count={0};
  lcp_xfrm_sync_sa_counter(&sa,&life,&count);assert(!sends);
  sleep(1);
  count.bytes=512;count.packets=4;
  lcp_xfrm_sync_sa_counter(&sa,&life,&count);
  struct xfrm_lifetime_cur a=read_sa(NULL);
  printf("%s original add=%llu after add=%llu use=%llu bytes=%llu packets=%llu\n",CODE,init.add_time,a.add_time,a.use_time,a.bytes,a.packets);
  assert(a.bytes==512 && a.packets==4 && sends==1);
  if(!FIXED){assert(!a.add_time && !a.use_time);return 0;}
#if FIXED
  assert(a.add_time==init.add_time && a.use_time>init.add_time);
  lcp_xfrm_sync_sa_counter(&sa,&life,&count);assert(sends==1);
  sleep(1);
  count.bytes=768;count.packets=6;
  lcp_xfrm_sync_sa_counter(&sa,&life,&count);
  struct xfrm_lifetime_cur b=read_sa(&life);
  assert(b.add_time==init.add_time && b.use_time==a.use_time && b.packets==6 && b.bytes==768);
  count.bytes=1024;count.packets=8;
  lcp_xfrm_sync_sa_counter(&sa,&life,&count);
  struct xfrm_lifetime_cur c=read_sa(NULL);
  assert(c.add_time==init.add_time && c.use_time==a.use_time && c.packets==8 && c.bytes==1024);
  assert(sends==3);
  count.bytes=1280;count.packets=10;
  life.sync.expired=1;
  lcp_xfrm_sync_sa_counter(&sa,&life,&count);assert(sends==3);
  life.sync.expired=0;life.sync.use_time=0;life.sync.add_time=0;
  lcp_xfrm_sync_sa_counter(&sa,&life,&count);assert(sends==3);
  life.sync.add_time=time(NULL)+3600;
  lcp_xfrm_sync_sa_counter(&sa,&life,&count);assert(sends==3);
  assert(life.sync.last_synced_packets==8);
  life.sync.add_time=init.add_time;
  lcp_xfrm_sync_sa_counter(&sa,&life,&count);assert(sends==4);
  assert(read_sa(NULL).packets==10);
  puts("PASS idle, first use, unchanged, repeat, reimport, expired, missing add, clock reversal and retry");
#endif
  nl_socket_free(nm->sk_xfrm);
}
