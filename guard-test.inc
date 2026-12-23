/* Test-only. Append only to a throwaway guard in an isolated VPP instance. */
static u32 calls;
static int dummy (vlib_main_t *vm, vnet_crypto_async_frame_t *f)
{
  calls++;
  return 0;
}
static clib_error_t *
probe (vlib_main_t *vm, unformat_input_t *input, vlib_cli_command_t *cmd)
{
  if (installed || hash_get_mem (crypto_main.engine_index_by_name,"dpdk_cryptodev"))
    return clib_error_return (0, "require isolated fresh instance");
  u32 id = vnet_crypto_register_engine (vm, "dpdk_cryptodev", 101, "isolated stub");
  for (int i=0;i<VNET_CRYPTO_N_OP_IDS;i++)
    if(aad_bytes[i]) vnet_crypto_register_enqueue_handler(vm,id,i,dummy);
  clib_error_t *err=guard_cli(vm,input,cmd);
  if (err) return err;
  u32 bi;
  if(vlib_buffer_alloc(vm,&bi,1)!=1) return clib_error_return (0,"alloc");
  vlib_buffer_t *b=vlib_get_buffer(vm,bi);
  b->current_data=0;b->current_length=1500;
  vnet_crypto_async_frame_t f; clib_memset (&f, 0, sizeof (f));
  f.n_elts=1;f.buffer_indices[0]=bi;
  f.elts[0]=(vnet_crypto_async_frame_elt_t){.crypto_start_offset=36,.crypto_total_length=1448,.iv=b->data-16,.aad=b->data-28,.tag=b->data+1484};
  int accepted=0,rejected=0;
  for(int i=0;i<VNET_CRYPTO_N_OP_IDS;i++)
    if(aad_bytes[i]){
      f.op=i;
      vnet_crypto_frame_enq_fn_t *fn=crypto_main.opt_data[i].handlers[VNET_CRYPTO_HANDLER_TYPE_ASYNC];
      accepted+=fn(vm,&f)==0;
      f.elts[0].tag++;
      rejected+=fn(vm,&f)<0;
      f.elts[0].tag--;
    }
  vlib_buffer_free_one(vm,bi);
  vlib_cli_output(vm,"valid %u rejected %u delivered %u",accepted,rejected,calls);
  return 0;
}
VLIB_CLI_COMMAND (test_only,static)={.path="test edge offline",.short_help="test edge offline",.function=probe,.function_arg=1};
