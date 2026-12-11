#ifndef ZVMATCH_RVV_QUERY_H
#define ZVMATCH_RVV_QUERY_H

#include <riscv_vector.h>

#ifndef ZVMATCH_QUERY_LMUL
#define ZVMATCH_QUERY_LMUL 8
#endif

#if ZVMATCH_QUERY_LMUL == 1
#define RVV_LMUL m1
#define RVV_MASK8 8
#define RVV_MASK16 16
#elif ZVMATCH_QUERY_LMUL == 2
#define RVV_LMUL m2
#define RVV_MASK8 4
#define RVV_MASK16 8
#elif ZVMATCH_QUERY_LMUL == 4
#define RVV_LMUL m4
#define RVV_MASK8 2
#define RVV_MASK16 4
#elif ZVMATCH_QUERY_LMUL == 8
#define RVV_LMUL m8
#define RVV_MASK8 1
#define RVV_MASK16 2
#else
#error "ZVMATCH_QUERY_LMUL must be 1, 2, 4, or 8"
#endif

#define RVV_CAT2_I(a, b) a##b
#define RVV_CAT2(a, b) RVV_CAT2_I(a, b)
#define RVV_CAT3_I(a, b, c) a##b##c
#define RVV_CAT3(a, b, c) RVV_CAT3_I(a, b, c)
#define RVV_CAT4_I(a, b, c, d) a##b##c##d
#define RVV_CAT4(a, b, c, d) RVV_CAT4_I(a, b, c, d)
#define RVV_CAT5_I(a, b, c, d, e) a##b##c##d##e
#define RVV_CAT5(a, b, c, d, e) RVV_CAT5_I(a, b, c, d, e)

typedef RVV_CAT3(vuint8, RVV_LMUL, _t) rvv_u8_t;
typedef RVV_CAT3(vuint16, RVV_LMUL, _t) rvv_u16_t;
typedef RVV_CAT3(vbool, RVV_MASK8, _t) rvv_mask8_t;
typedef RVV_CAT3(vbool, RVV_MASK16, _t) rvv_mask16_t;

#define rvv_setvl_e8 RVV_CAT2(__riscv_vsetvl_e8, RVV_LMUL)
#define rvv_setvlmax_e8 RVV_CAT2(__riscv_vsetvlmax_e8, RVV_LMUL)
#define rvv_load_u8 RVV_CAT3(__riscv_vle8_v_u8, RVV_LMUL, )
#define rvv_store_u8 RVV_CAT3(__riscv_vse8_v_u8, RVV_LMUL, )
#define rvv_move_u8 RVV_CAT3(__riscv_vmv_v_x_u8, RVV_LMUL, )
#define rvv_merge_u8 RVV_CAT3(__riscv_vmerge_vxm_u8, RVV_LMUL, )
#define rvv_match_vx_u8 RVV_CAT4(__riscv_vmmatch_vx_u8, RVV_LMUL, _b, RVV_MASK8)
#define rvv_match_vs_u8 RVV_CAT4(__riscv_vmmatch_vs_u8, RVV_LMUL, _b, RVV_MASK8)
#define rvv_cmpeq_vx_u8 RVV_CAT4(__riscv_vmseq_vx_u8, RVV_LMUL, _b, RVV_MASK8)
#define rvv_cmpeq_vv_u8 RVV_CAT4(__riscv_vmseq_vv_u8, RVV_LMUL, _b, RVV_MASK8)
#define rvv_cmpne_vx_u8 RVV_CAT4(__riscv_vmsne_vx_u8, RVV_LMUL, _b, RVV_MASK8)
#define rvv_cmpne_vx_u8_mu                                                     \
  RVV_CAT5(__riscv_vmsne_vx_u8, RVV_LMUL, _b, RVV_MASK8, _mu)
#define rvv_cmpgtu_vx_u8 RVV_CAT4(__riscv_vmsgtu_vx_u8, RVV_LMUL, _b, RVV_MASK8)
#define rvv_add_vx_u8 RVV_CAT3(__riscv_vadd_vx_u8, RVV_LMUL, )
#define rvv_add_vi_u8 RVV_CAT3(__riscv_vadd_vi_u8, RVV_LMUL, )
#define rvv_sub_vx_u8 RVV_CAT3(__riscv_vsub_vx_u8, RVV_LMUL, )
#define rvv_and_vx_u8 RVV_CAT3(__riscv_vand_vx_u8, RVV_LMUL, )
#define rvv_and_vv_u8 RVV_CAT3(__riscv_vand_vv_u8, RVV_LMUL, )
#define rvv_or_vv_u8 RVV_CAT3(__riscv_vor_vv_u8, RVV_LMUL, )
#define rvv_srl_vx_u8 RVV_CAT3(__riscv_vsrl_vx_u8, RVV_LMUL, )
#define rvv_srl_vi_u8 RVV_CAT3(__riscv_vsrl_vi_u8, RVV_LMUL, )
#define rvv_gather_u8 RVV_CAT3(__riscv_vrgather_vv_u8, RVV_LMUL, )

#define rvv_setvl_e16 RVV_CAT2(__riscv_vsetvl_e16, RVV_LMUL)
#define rvv_setvlmax_e16 RVV_CAT2(__riscv_vsetvlmax_e16, RVV_LMUL)
#define rvv_load_u16 RVV_CAT3(__riscv_vle16_v_u16, RVV_LMUL, )
#define rvv_store_u16 RVV_CAT3(__riscv_vse16_v_u16, RVV_LMUL, )
#define rvv_move_u16 RVV_CAT3(__riscv_vmv_v_x_u16, RVV_LMUL, )
#define rvv_merge_u16 RVV_CAT3(__riscv_vmerge_vxm_u16, RVV_LMUL, )
#define rvv_match_vx_u16                                                       \
  RVV_CAT4(__riscv_vmmatch_vx_u16, RVV_LMUL, _b, RVV_MASK16)
#define rvv_match_vs_u16                                                       \
  RVV_CAT4(__riscv_vmmatch_vs_u16, RVV_LMUL, _b, RVV_MASK16)
#define rvv_cmpeq_vx_u16                                                       \
  RVV_CAT4(__riscv_vmseq_vx_u16, RVV_LMUL, _b, RVV_MASK16)
#define rvv_cmpne_vx_u16                                                       \
  RVV_CAT4(__riscv_vmsne_vx_u16, RVV_LMUL, _b, RVV_MASK16)
#define rvv_cmpne_vx_u16_mu                                                    \
  RVV_CAT5(__riscv_vmsne_vx_u16, RVV_LMUL, _b, RVV_MASK16, _mu)

#define rvv_mask_or8 RVV_CAT2(__riscv_vmor_mm_b, RVV_MASK8)
#define rvv_mask_not8 RVV_CAT2(__riscv_vmnot_m_b, RVV_MASK8)
#define rvv_mask_nor8 RVV_CAT2(__riscv_vmnor_mm_b, RVV_MASK8)
#define rvv_mask_first8 RVV_CAT2(__riscv_vfirst_m_b, RVV_MASK8)
#define rvv_mask_pop8 RVV_CAT2(__riscv_vcpop_m_b, RVV_MASK8)
#define rvv_mask_store8 RVV_CAT2(__riscv_vsm_v_b, RVV_MASK8)
#define rvv_mask_sof8 RVV_CAT2(__riscv_vmsof_m_b, RVV_MASK8)
#define rvv_mask_andn8 RVV_CAT2(__riscv_vmandn_mm_b, RVV_MASK8)

#define rvv_mask_or16 RVV_CAT2(__riscv_vmor_mm_b, RVV_MASK16)
#define rvv_mask_not16 RVV_CAT2(__riscv_vmnot_m_b, RVV_MASK16)
#define rvv_mask_first16 RVV_CAT2(__riscv_vfirst_m_b, RVV_MASK16)
#define rvv_mask_pop16 RVV_CAT2(__riscv_vcpop_m_b, RVV_MASK16)

#endif
