from pathlib import Path
for name in ['before','after']:
    src=Path(name+'.c').read_text()
    def part(a,b):
        start=src.index(a)
        return src[start:src.index(b,start)]
    Path(name+'.inc').write_text(part('typedef struct sa_counter_sync','static inline int')+'\n'+
      'static sa_life_limits_t import_sa(struct xfrmnl_sa *sa){sa_life_limits_t lifetime={0};u32 id=0;\n'+
      part('  lifetime.reqid = xfrmnl_sa_get_reqid','  proto =')+'return lifetime;}\n'+
      part('static u8\nlcp_xfrm_send_newae','u8\ncheck_for_expiry'))
