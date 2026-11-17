#include "mono_bridge.h"

void m_mono_add_internal_call(y0_ctx* c);
static void m_mono_add_internal_call_internal(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[1])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_add_internal_call_with_flags(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, int32_t))y0_mono_ptr[2])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_aot_register_module(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[3])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_array_addr_with_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int32_t, uint64_t))y0_mono_ptr[4])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_array_class_get(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[5])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_array_clone(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[6])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_array_element_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[7])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_array_length(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[8])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_array_new(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[9])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_array_new_full(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[10])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_array_new_specific(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[11])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_assemblies_cleanup(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[12])(); y0_tls_ctx = p; }
static void m_mono_assemblies_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[13])()); y0_tls_ctx = p; }
static void m_mono_assembly_addref(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[14])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_assembly_close(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[15])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_assembly_fill_assembly_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[16])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_assembly_foreach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[17])(y0_mono_callback(ARG(c, 0), "vii"), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_assembly_get_assemblyref(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, int32_t, uint64_t))y0_mono_ptr[18])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_assembly_get_image(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[19])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_assembly_get_image_internal(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[20])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_assembly_get_main(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[21])()); y0_tls_ctx = p; }
static void m_mono_assembly_get_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[22])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_assembly_get_name_internal(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[23])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_assembly_get_object(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[24])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_assembly_getrootdir(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[25])()); y0_tls_ctx = p; }
static void m_mono_assembly_invoke_load_hook(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[26])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_assembly_invoke_search_hook(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[27])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_assembly_load(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[28])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_assembly_load_from(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[29])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_assembly_load_from_full(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t, int32_t))y0_mono_ptr[30])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (int32_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_assembly_load_full(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t, int32_t))y0_mono_ptr[31])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (int32_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_assembly_load_full_alc(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[32])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_assembly_load_module(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[33])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_assembly_load_module_checked(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint64_t))y0_mono_ptr[34])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_assembly_load_reference(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, int32_t))y0_mono_ptr[35])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_assembly_load_references(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[36])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_assembly_load_with_partial_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[37])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_assembly_loaded(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[38])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_assembly_loaded_full(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int32_t))y0_mono_ptr[39])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_assembly_name_free(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[40])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_assembly_name_get_culture(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[41])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_assembly_name_get_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[42])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_assembly_name_get_pubkeytoken(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[43])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_assembly_name_get_version(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint16_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[44])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_assembly_name_new(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[45])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_assembly_name_parse(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[46])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_assembly_names_equal(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[47])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_assembly_open(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[48])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_assembly_open_full(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, int32_t))y0_mono_ptr[49])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_assembly_set_main(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[50])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_assembly_setrootdir(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[51])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_bitset_alloc_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint32_t, uint32_t))y0_mono_ptr[52])((uint32_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_bitset_clear(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint32_t))y0_mono_ptr[53])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_bitset_clear_all(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[54])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_bitset_clone(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[55])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_bitset_copyto(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[56])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_bitset_count(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[57])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_bitset_equal(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[58])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_bitset_find_first(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, int32_t))y0_mono_ptr[59])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_bitset_find_first_unset(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, int32_t))y0_mono_ptr[60])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_bitset_find_last(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, int32_t))y0_mono_ptr[61])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_bitset_find_start(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[62])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_bitset_foreach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[63])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "vii"), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_bitset_free(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[64])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_bitset_intersection(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[65])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_bitset_intersection_2(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[66])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_bitset_invert(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[67])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_bitset_mem_new(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint32_t))y0_mono_ptr[68])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_bitset_new(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint32_t, uint32_t))y0_mono_ptr[69])((uint32_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_bitset_set(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint32_t))y0_mono_ptr[70])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_bitset_set_all(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[71])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_bitset_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[72])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_bitset_sub(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[73])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_bitset_test(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint32_t))y0_mono_ptr[74])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_bitset_test_bulk(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[75])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_bitset_union(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[76])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_bounded_array_class_get(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, int32_t))y0_mono_ptr[77])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (int32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_callspec_cleanup(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[78])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_callspec_eval(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[79])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_callspec_eval_exception(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[80])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_callspec_parse(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[81])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_check_corlib_version(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[82])()); y0_tls_ctx = p; }
static void m_mono_class_array_element_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[83])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_data_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[84])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_describe_statics(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[85])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_class_enum_basetype(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[86])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_from_generic_parameter(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, int32_t))y0_mono_ptr[87])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_class_from_mono_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[88])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_from_mono_type_internal(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[89])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_from_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[90])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_class_from_name_case(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[91])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_class_from_typeref(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[92])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_class_from_typeref_checked(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint64_t))y0_mono_ptr[93])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_class_get(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[94])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_class_get_byref_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[95])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_get_checked(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint64_t))y0_mono_ptr[96])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_class_get_context(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[97])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_get_element_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[98])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_get_event_token(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[99])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_get_events(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[100])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_class_get_field(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[101])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_class_get_field_from_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[102])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_class_get_field_token(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[103])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_get_fields(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[104])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_class_get_flags(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[105])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_get_full(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint64_t))y0_mono_ptr[106])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_class_get_image(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[107])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_get_interfaces(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[108])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_class_get_method_from_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, int32_t))y0_mono_ptr[109])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_class_get_method_from_name_flags(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, int32_t, int32_t))y0_mono_ptr[110])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2), (int32_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_class_get_methods(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[111])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_class_get_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[112])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_get_namespace(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[113])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_get_nested_types(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[114])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_class_get_nesting_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[115])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_get_nullable_param(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[116])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_get_parent(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[117])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_get_properties(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[118])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_class_get_property_from_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[119])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_class_get_property_token(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[120])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_get_rank(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[121])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_get_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[122])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_get_type_token(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[123])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_get_userdata(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[124])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_get_userdata_offset(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[125])()); y0_tls_ctx = p; }
static void m_mono_class_implements_interface(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[126])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_class_inflate_generic_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[127])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_class_inflate_generic_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[128])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_class_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[129])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_instance_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[130])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_interface_offset(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[131])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_class_is_assignable_from(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[132])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_class_is_blittable(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[133])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_is_delegate(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[134])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_is_enum(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[135])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_is_generic(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[136])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_is_inflated(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[137])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_is_nullable(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[138])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_is_subclass_of(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, int32_t))y0_mono_ptr[139])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_class_is_valid_enum(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[140])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_is_valuetype(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[141])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_min_align(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[142])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_name_from_token(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[143])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_class_num_events(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[144])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_num_fields(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[145])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_num_methods(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[146])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_num_properties(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[147])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_class_set_userdata(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[148])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_class_value_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[149])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_class_vtable(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[150])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_cli_rva_image_map(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint32_t))y0_mono_ptr[151])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_compile_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[152])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_conc_hashtable_destroy(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[153])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_conc_hashtable_foreach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[154])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "viii"), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_conc_hashtable_foreach_steal(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[155])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "iiii"), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_conc_hashtable_insert(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[156])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_conc_hashtable_lookup(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[157])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_conc_hashtable_new(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[158])(y0_mono_callback(ARG(c, 0), "ii"), y0_mono_callback(ARG(c, 1), "iii"))); y0_tls_ctx = p; }
static void m_mono_conc_hashtable_new_full(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[159])(y0_mono_callback(ARG(c, 0), "ii"), y0_mono_callback(ARG(c, 1), "iii"), y0_mono_callback(ARG(c, 2), "vi"), y0_mono_callback(ARG(c, 3), "vi"))); y0_tls_ctx = p; }
static void m_mono_conc_hashtable_remove(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[160])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_config_cleanup(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[161])(); y0_tls_ctx = p; }
static void m_mono_config_for_assembly(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[162])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_config_get_cpu(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[163])()); y0_tls_ctx = p; }
static void m_mono_config_get_os(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[164])()); y0_tls_ctx = p; }
static void m_mono_config_get_wordsize(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[165])()); y0_tls_ctx = p; }
static void m_mono_config_is_server_mode(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[166])()); y0_tls_ctx = p; }
static void m_mono_config_parse(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[167])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_config_parse_memory(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[168])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_config_set_server_mode(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t))y0_mono_ptr[169])((int32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_config_string_for_assembly_file(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[170])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_context_get(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[171])()); y0_tls_ctx = p; }
static void m_mono_context_get_desc(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[172])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_context_get_domain_id(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[173])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_context_get_id(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[174])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_context_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[175])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_context_set(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[176])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_counter_get_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[177])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_counter_get_section(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[178])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_counter_get_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[179])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_counter_get_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[180])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_counter_get_unit(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[181])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_counter_get_variance(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[182])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_counters_cleanup(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[183])(); y0_tls_ctx = p; }
static void m_mono_counters_dump(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t, uint64_t))y0_mono_ptr[184])((int32_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_counters_enable(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t))y0_mono_ptr[185])((int32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_counters_foreach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[186])(y0_mono_callback(ARG(c, 0), "iii"), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_counters_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[187])(); y0_tls_ctx = p; }
static void m_mono_counters_on_register(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[188])(y0_mono_callback(ARG(c, 0), "vi")); y0_tls_ctx = p; }
static void m_mono_counters_register(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[189])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_counters_register_with_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t, int32_t))y0_mono_ptr[190])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (int32_t)ARG(c, 3)); y0_tls_ctx = p; }
static void m_mono_counters_sample(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, int32_t))y0_mono_ptr[191])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_cpu_count(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[192])()); y0_tls_ctx = p; }
static void m_mono_create_new_bundled_satellite_assembly(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t, uint32_t))y0_mono_ptr[193])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint32_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_custom_attrs_construct(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[194])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_custom_attrs_free(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[195])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_custom_attrs_from_assembly(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[196])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_custom_attrs_from_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[197])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_custom_attrs_from_event(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[198])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_custom_attrs_from_field(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[199])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_custom_attrs_from_index(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[200])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_custom_attrs_from_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[201])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_custom_attrs_from_param(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[202])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_custom_attrs_from_property(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[203])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_custom_attrs_get_attr(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[204])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_custom_attrs_get_attrs(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[205])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_custom_attrs_has_attr(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[206])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_dangerous_add_raw_internal_call(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[207])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_debug_add_delegate_trampoline(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, int32_t))y0_mono_ptr[208])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_debug_add_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[209])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_debug_cleanup(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[210])(); y0_tls_ctx = p; }
static void m_mono_debug_close_image(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[211])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_debug_close_mono_symbol_file(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[212])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_debug_domain_create(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[213])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_debug_domain_unload(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[214])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_debug_enabled(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[215])()); y0_tls_ctx = p; }
static void m_mono_debug_find_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[216])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_debug_free_locals(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[217])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_debug_free_method_jit_info(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[218])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_debug_free_source_location(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[219])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_debug_get_handle(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[220])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_debug_il_offset_from_address(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, uint32_t))y0_mono_ptr[221])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_debug_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t))y0_mono_ptr[222])((int32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_debug_lookup_locals(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[223])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_debug_lookup_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[224])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_debug_lookup_method_addresses(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[225])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_debug_lookup_source_location(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint64_t))y0_mono_ptr[226])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_debug_lookup_source_location_by_il(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint64_t))y0_mono_ptr[227])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_debug_method_lookup_location(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int32_t))y0_mono_ptr[228])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_debug_open_image_from_memory(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, int32_t))y0_mono_ptr[229])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_debug_open_mono_symbols(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, int32_t, int32_t))y0_mono_ptr[230])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2), (int32_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_debug_print_stack_frame(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint64_t))y0_mono_ptr[231])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_debug_print_vars(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, int32_t))y0_mono_ptr[232])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_debug_remove_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[233])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_debug_symfile_free_location(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[234])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_debug_symfile_is_loaded(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[235])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_debug_symfile_lookup_locals(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[236])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_debug_symfile_lookup_location(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[237])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_debug_symfile_lookup_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[238])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_debugger_agent_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[239])(); y0_tls_ctx = p; }
static void m_mono_debugger_agent_parse_options(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[240])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_debugger_agent_register_transport(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[241])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_debugger_agent_transport_handshake(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[242])()); y0_tls_ctx = p; }
static void m_mono_debugger_disconnect(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[243])(); y0_tls_ctx = p; }
static void m_mono_debugger_get_generate_debug_info(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[244])()); y0_tls_ctx = p; }
static void m_mono_debugger_insert_breakpoint(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, int32_t))y0_mono_ptr[245])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_debugger_install_attach_detach_callback(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[246])(y0_mono_callback(ARG(c, 0), "vi")); y0_tls_ctx = p; }
static void m_mono_debugger_method_has_breakpoint(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[247])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_debugger_run_finally(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[248])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_debugger_set_generate_debug_info(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t))y0_mono_ptr[249])((int32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_declsec_flags_from_assembly(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[250])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_declsec_flags_from_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[251])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_declsec_flags_from_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[252])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_declsec_get_assembly_action(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint8_t (*)(uint64_t, uint32_t, uint64_t))y0_mono_ptr[253])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_declsec_get_class_action(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint8_t (*)(uint64_t, uint32_t, uint64_t))y0_mono_ptr[254])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_declsec_get_demands(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint8_t (*)(uint64_t, uint64_t))y0_mono_ptr[255])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_declsec_get_inheritdemands_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint8_t (*)(uint64_t, uint64_t))y0_mono_ptr[256])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_declsec_get_inheritdemands_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint8_t (*)(uint64_t, uint64_t))y0_mono_ptr[257])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_declsec_get_linkdemands(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint8_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[258])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_declsec_get_method_action(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint8_t (*)(uint64_t, uint32_t, uint64_t))y0_mono_ptr[259])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_digest_get_public_token(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint32_t))y0_mono_ptr[260])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint32_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_disasm_code(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[261])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_disasm_code_one(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[262])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
void m_mono_dl_fallback_register(y0_ctx* c);
static void m_mono_dl_fallback_unregister(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[264])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_dllmap_insert(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[265])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3), (uint64_t)ARG(c, 4)); y0_tls_ctx = p; }
static void m_mono_domain_assembly_foreach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[266])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "vii"), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_domain_assembly_open(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[267])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_domain_create(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[268])()); y0_tls_ctx = p; }
static void m_mono_domain_create_appdomain(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[269])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_domain_ensure_entry_assembly(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[270])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_domain_finalize(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint32_t))y0_mono_ptr[271])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_domain_foreach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[272])(y0_mono_callback(ARG(c, 0), "vii"), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_domain_free(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, int32_t))y0_mono_ptr[273])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_domain_from_appdomain(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[274])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_domain_get(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[275])()); y0_tls_ctx = p; }
static void m_mono_domain_get_by_id(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(int32_t))y0_mono_ptr[276])((int32_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_domain_get_friendly_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[277])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_domain_get_id(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[278])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_domain_has_type_resolve(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[279])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_domain_is_unloading(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[280])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_domain_jit_foreach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[281])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "viiii"), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_domain_owns_vtable_slot(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[282])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_domain_set(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, int32_t))y0_mono_ptr[283])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_domain_set_config(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[284])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_domain_set_internal(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[285])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_domain_try_type_resolve(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[286])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_domain_try_unload(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[287])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), y0_mono_callback(ARG(c, 2), "vi")); y0_tls_ctx = p; }
static void m_mono_domain_unload(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[288])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_ee_api_version(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[289])()); y0_tls_ctx = p; }
static void m_mono_ee_interp_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[290])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_environment_exitcode_get(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[291])()); y0_tls_ctx = p; }
static void m_mono_environment_exitcode_set(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t))y0_mono_ptr[292])((int32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_error_cleanup(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[293])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_error_get_error_code(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint16_t (*)(uint64_t))y0_mono_ptr[294])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_error_get_message(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[295])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_error_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[296])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_error_init_flags(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint16_t))y0_mono_ptr[297])((uint64_t)ARG(c, 0), (uint16_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_error_ok(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[298])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_escape_uri_string(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[299])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_event_get_add_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[300])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_event_get_flags(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[301])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_event_get_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[302])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_event_get_object(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[303])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_event_get_parent(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[304])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_event_get_raise_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[305])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_event_get_remove_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[306])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_exception_from_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[307])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_exception_from_name_domain(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[308])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_exception_from_name_msg(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[309])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_exception_from_name_two_strings(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[310])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3), (uint64_t)ARG(c, 4))); y0_tls_ctx = p; }
static void m_mono_exception_from_token(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[311])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_exception_from_token_two_strings(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint64_t, uint64_t))y0_mono_ptr[312])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_exception_walk_trace(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[313])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "iiiiii"), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_field_from_token(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint64_t, uint64_t))y0_mono_ptr[314])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_field_full_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[315])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_field_get_data(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[316])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_field_get_flags(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[317])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_field_get_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[318])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_field_get_object(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[319])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_field_get_offset(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[320])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_field_get_parent(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[321])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_field_get_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[322])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_field_get_value(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[323])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_field_get_value_object(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[324])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_field_set_value(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[325])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_field_static_get_value(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[326])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_field_static_set_value(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[327])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_file_map(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int32_t, int32_t, uint64_t, uint64_t))y0_mono_ptr[328])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1), (int32_t)ARG(c, 2), (uint64_t)ARG(c, 3), (uint64_t)ARG(c, 4))); y0_tls_ctx = p; }
static void m_mono_file_map_close(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[329])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_file_map_error(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int32_t, int32_t, uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[330])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1), (int32_t)ARG(c, 2), (uint64_t)ARG(c, 3), (uint64_t)ARG(c, 4), (uint64_t)ARG(c, 5), (uint64_t)ARG(c, 6))); y0_tls_ctx = p; }
static void m_mono_file_map_fd(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[331])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_file_map_fileio(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int32_t, int32_t, uint64_t, uint64_t))y0_mono_ptr[332])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1), (int32_t)ARG(c, 2), (uint64_t)ARG(c, 3), (uint64_t)ARG(c, 4))); y0_tls_ctx = p; }
static void m_mono_file_map_open(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[333])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_file_map_set_allocator(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[334])(y0_mono_callback(ARG(c, 0), "ii"), y0_mono_callback(ARG(c, 1), "vi")); y0_tls_ctx = p; }
static void m_mono_file_map_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[335])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_file_unmap(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[336])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_file_unmap_fileio(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[337])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_free(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[338])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_free_bstr(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[339])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_free_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[340])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_free_verify_list(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[341])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_g_hash_table_destroy(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[342])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_g_hash_table_find(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[343])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "iiii"), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_g_hash_table_foreach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[344])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "viii"), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_g_hash_table_foreach_remove(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[345])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "iiii"), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_g_hash_table_insert(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[346])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_g_hash_table_lookup(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[347])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_g_hash_table_lookup_extended(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[348])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_g_hash_table_new_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t, int32_t, uint64_t, uint64_t))y0_mono_ptr[349])(y0_mono_callback(ARG(c, 0), "ii"), y0_mono_callback(ARG(c, 1), "iii"), (uint64_t)ARG(c, 2), (int32_t)ARG(c, 3), (uint64_t)ARG(c, 4), (uint64_t)ARG(c, 5))); y0_tls_ctx = p; }
static void m_mono_g_hash_table_print_stats(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[350])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_g_hash_table_remove(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[351])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_g_hash_table_replace(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[352])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_g_hash_table_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[353])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_gc_collect(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t))y0_mono_ptr[354])((int32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_gc_collect_a_little(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[355])()); y0_tls_ctx = p; }
static void m_mono_gc_collection_count(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(int32_t))y0_mono_ptr[356])((int32_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_gc_finalize_notify(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[357])(); y0_tls_ctx = p; }
static void m_mono_gc_get_generation(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[358])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_gc_get_heap_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[359])()); y0_tls_ctx = p; }
static void m_mono_gc_get_max_time_slice_ns(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[360])()); y0_tls_ctx = p; }
static void m_mono_gc_get_used_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[361])()); y0_tls_ctx = p; }
static void m_mono_gc_init_finalizer_thread(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[362])(); y0_tls_ctx = p; }
static void m_mono_gc_invoke_finalizers(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[363])()); y0_tls_ctx = p; }
static void m_mono_gc_is_incremental(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint8_t (*)(void))y0_mono_ptr[364])()); y0_tls_ctx = p; }
static void m_mono_gc_max_generation(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[365])()); y0_tls_ctx = p; }
static void m_mono_gc_pending_finalizers(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint8_t (*)(void))y0_mono_ptr[366])()); y0_tls_ctx = p; }
static void m_mono_gc_reference_queue_add(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[367])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_gc_reference_queue_free(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[368])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_gc_reference_queue_new(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[369])(y0_mono_callback(ARG(c, 0), "vi"))); y0_tls_ctx = p; }
static void m_mono_gc_register_finalizer_callbacks(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[370])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_gc_register_root(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, uint64_t, int32_t, uint64_t, uint64_t))y0_mono_ptr[371])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (int32_t)ARG(c, 3), (uint64_t)ARG(c, 4), (uint64_t)ARG(c, 5))); y0_tls_ctx = p; }
static void m_mono_gc_set_incremental(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint8_t))y0_mono_ptr[372])((uint8_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_gc_set_max_time_slice_ns(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[373])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_gc_start_incremental_collection(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[374])(); y0_tls_ctx = p; }
static void m_mono_gc_toggleref_add(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, int32_t))y0_mono_ptr[375])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_gc_toggleref_register_callback(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[376])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_gc_walk_heap(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(int32_t, uint64_t, uint64_t))y0_mono_ptr[377])((int32_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "iiiiiiii"), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_gc_wbarrier_arrayref_copy(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, int32_t))y0_mono_ptr[378])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_gc_wbarrier_generic_nostore(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[379])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_gc_wbarrier_generic_store(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[380])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_gc_wbarrier_generic_store_atomic(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[381])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_gc_wbarrier_object_copy(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[382])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_gc_wbarrier_set_arrayref(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[383])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_gc_wbarrier_set_field(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[384])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_gc_wbarrier_value_copy(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, int32_t, uint64_t))y0_mono_ptr[385])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2), (uint64_t)ARG(c, 3)); y0_tls_ctx = p; }
static void m_mono_gchandle_free(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint32_t))y0_mono_ptr[386])((uint32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_gchandle_free_v2(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[387])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_gchandle_get_target(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint32_t))y0_mono_ptr[388])((uint32_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_gchandle_get_target_v2(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[389])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_gchandle_is_in_domain(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint32_t, uint64_t))y0_mono_ptr[390])((uint32_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_gchandle_is_in_domain_v2(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[391])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_gchandle_new(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, int32_t))y0_mono_ptr[392])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_gchandle_new_v2(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int32_t))y0_mono_ptr[393])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_gchandle_new_weakref(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, int32_t))y0_mono_ptr[394])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_gchandle_new_weakref_v2(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int32_t))y0_mono_ptr[395])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_get_array_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[396])()); y0_tls_ctx = p; }
static void m_mono_get_boolean_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[397])()); y0_tls_ctx = p; }
static void m_mono_get_byte_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[398])()); y0_tls_ctx = p; }
static void m_mono_get_char_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[399])()); y0_tls_ctx = p; }
static void m_mono_get_config_dir(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[400])()); y0_tls_ctx = p; }
static void m_mono_get_corlib(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[401])()); y0_tls_ctx = p; }
static void m_mono_get_dbnull_object(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[402])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_get_delegate_begin_invoke(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[403])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_get_delegate_end_invoke(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[404])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_get_delegate_invoke(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[405])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_get_double_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[406])()); y0_tls_ctx = p; }
static void m_mono_get_enum_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[407])()); y0_tls_ctx = p; }
static void m_mono_get_exception_appdomain_unloaded(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[408])()); y0_tls_ctx = p; }
static void m_mono_get_exception_argument(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[409])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_get_exception_argument_null(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[410])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_get_exception_argument_out_of_range(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[411])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_get_exception_arithmetic(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[412])()); y0_tls_ctx = p; }
static void m_mono_get_exception_array_type_mismatch(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[413])()); y0_tls_ctx = p; }
static void m_mono_get_exception_bad_image_format(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[414])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_get_exception_bad_image_format2(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[415])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_get_exception_cannot_unload_appdomain(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[416])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_get_exception_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[417])()); y0_tls_ctx = p; }
static void m_mono_get_exception_divide_by_zero(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[418])()); y0_tls_ctx = p; }
static void m_mono_get_exception_execution_engine(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[419])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_get_exception_field_access(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[420])()); y0_tls_ctx = p; }
static void m_mono_get_exception_file_not_found(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[421])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_get_exception_file_not_found2(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[422])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_get_exception_index_out_of_range(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[423])()); y0_tls_ctx = p; }
static void m_mono_get_exception_invalid_cast(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[424])()); y0_tls_ctx = p; }
static void m_mono_get_exception_invalid_operation(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[425])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_get_exception_io(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[426])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_get_exception_method_access(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[427])()); y0_tls_ctx = p; }
static void m_mono_get_exception_missing_field(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[428])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_get_exception_missing_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[429])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_get_exception_not_implemented(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[430])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_get_exception_not_supported(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[431])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_get_exception_null_reference(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[432])()); y0_tls_ctx = p; }
static void m_mono_get_exception_out_of_memory(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[433])()); y0_tls_ctx = p; }
static void m_mono_get_exception_overflow(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[434])()); y0_tls_ctx = p; }
static void m_mono_get_exception_reflection_type_load(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[435])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_get_exception_runtime_wrapped(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[436])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_get_exception_security(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[437])()); y0_tls_ctx = p; }
static void m_mono_get_exception_serialization(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[438])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_get_exception_stack_overflow(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[439])()); y0_tls_ctx = p; }
static void m_mono_get_exception_synchronization_lock(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[440])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_get_exception_thread_abort(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[441])()); y0_tls_ctx = p; }
static void m_mono_get_exception_thread_interrupted(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[442])()); y0_tls_ctx = p; }
static void m_mono_get_exception_thread_state(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[443])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_get_exception_type_initialization(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[444])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_get_exception_type_load(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[445])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_get_inflated_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[446])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_get_int16_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[447])()); y0_tls_ctx = p; }
static void m_mono_get_int32_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[448])()); y0_tls_ctx = p; }
static void m_mono_get_int64_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[449])()); y0_tls_ctx = p; }
static void m_mono_get_intptr_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[450])()); y0_tls_ctx = p; }
static void m_mono_get_machine_config(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[451])()); y0_tls_ctx = p; }
static void m_mono_get_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint64_t))y0_mono_ptr[452])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_get_method_constrained(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[453])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3), (uint64_t)ARG(c, 4))); y0_tls_ctx = p; }
static void m_mono_get_method_full(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint64_t, uint64_t))y0_mono_ptr[454])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_get_object_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[455])()); y0_tls_ctx = p; }
static void m_mono_get_root_domain(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[456])()); y0_tls_ctx = p; }
static void m_mono_get_runtime_build_info(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[457])()); y0_tls_ctx = p; }
static void m_mono_get_sbyte_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[458])()); y0_tls_ctx = p; }
static void m_mono_get_single_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[459])()); y0_tls_ctx = p; }
static void m_mono_get_string_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[460])()); y0_tls_ctx = p; }
static void m_mono_get_thread_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[461])()); y0_tls_ctx = p; }
static void m_mono_get_uint16_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[462])()); y0_tls_ctx = p; }
static void m_mono_get_uint32_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[463])()); y0_tls_ctx = p; }
static void m_mono_get_uint64_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[464])()); y0_tls_ctx = p; }
static void m_mono_get_uintptr_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[465])()); y0_tls_ctx = p; }
static void m_mono_get_void_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[466])()); y0_tls_ctx = p; }
static void m_mono_guid_to_string(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[467])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_guid_to_string_minimal(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[468])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_hazard_pointer_get(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[469])()); y0_tls_ctx = p; }
static void m_mono_icall_table_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[470])(); y0_tls_ctx = p; }
static void m_mono_image_add_to_name_cache(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t, uint32_t))y0_mono_ptr[471])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint32_t)ARG(c, 3)); y0_tls_ctx = p; }
static void m_mono_image_addref(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[472])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_image_close(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[473])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_image_ensure_section(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[474])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_image_ensure_section_idx(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, int32_t))y0_mono_ptr[475])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_image_fixup_vtable(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[476])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_image_get_assembly(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[477])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_image_get_entry_point(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[478])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_image_get_filename(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[479])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_image_get_guid(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[480])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_image_get_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[481])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_image_get_public_key(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[482])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_image_get_resource(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint64_t))y0_mono_ptr[483])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_image_get_strong_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[484])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_image_get_table_info(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int32_t))y0_mono_ptr[485])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_image_get_table_rows(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, int32_t))y0_mono_ptr[486])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_image_has_authenticode_entry(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[487])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_image_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[488])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_image_init_name_cache(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[489])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_image_is_dynamic(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[490])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_image_load_file_for_image(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int32_t))y0_mono_ptr[491])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_image_load_module(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int32_t))y0_mono_ptr[492])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_image_loaded(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[493])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_image_loaded_by_guid(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[494])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_image_loaded_by_guid_full(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int32_t))y0_mono_ptr[495])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_image_loaded_full(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int32_t))y0_mono_ptr[496])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_image_lookup_resource(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint32_t, uint64_t))y0_mono_ptr[497])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint32_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_image_open(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[498])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_image_open_from_data(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, int32_t, uint64_t))y0_mono_ptr[499])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (int32_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_image_open_from_data_alc(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint32_t, int32_t, uint64_t, uint64_t))y0_mono_ptr[500])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint32_t)ARG(c, 2), (int32_t)ARG(c, 3), (uint64_t)ARG(c, 4), (uint64_t)ARG(c, 5))); y0_tls_ctx = p; }
static void m_mono_image_open_from_data_full(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, int32_t, uint64_t, int32_t))y0_mono_ptr[501])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (int32_t)ARG(c, 2), (uint64_t)ARG(c, 3), (int32_t)ARG(c, 4))); y0_tls_ctx = p; }
static void m_mono_image_open_from_data_with_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, int32_t, uint64_t, int32_t, uint64_t))y0_mono_ptr[502])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (int32_t)ARG(c, 2), (uint64_t)ARG(c, 3), (int32_t)ARG(c, 4), (uint64_t)ARG(c, 5))); y0_tls_ctx = p; }
static void m_mono_image_open_full(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, int32_t))y0_mono_ptr[503])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_image_rva_map(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[504])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_image_strerror(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(int32_t))y0_mono_ptr[505])((int32_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_image_strong_name_position(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint64_t))y0_mono_ptr[506])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_images_cleanup(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[507])(); y0_tls_ctx = p; }
static void m_mono_images_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[508])(); y0_tls_ctx = p; }
static void m_mono_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[509])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_init_from_assembly(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[510])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_init_version(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[511])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_install_assembly_load_hook(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[512])(y0_mono_callback(ARG(c, 0), "vii"), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_install_assembly_postload_refonly_search_hook(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[513])(y0_mono_callback(ARG(c, 0), "iii"), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_install_assembly_postload_search_hook(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[514])(y0_mono_callback(ARG(c, 0), "iii"), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_install_assembly_preload_hook(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[515])(y0_mono_callback(ARG(c, 0), "iiii"), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_install_assembly_preload_hook_v3(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, int32_t))y0_mono_ptr[516])(y0_mono_callback(ARG(c, 0), "iiiiii"), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_install_assembly_refonly_preload_hook(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[517])(y0_mono_callback(ARG(c, 0), "iiii"), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_install_assembly_refonly_search_hook(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[518])(y0_mono_callback(ARG(c, 0), "iii"), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_install_assembly_search_hook(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[519])(y0_mono_callback(ARG(c, 0), "iii"), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_install_ftnptr_eh_callback(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[520])(y0_mono_callback(ARG(c, 0), "vi")); y0_tls_ctx = p; }
static void m_mono_install_load_aot_data_hook(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[521])(y0_mono_callback(ARG(c, 0), "iiiii"), y0_mono_callback(ARG(c, 1), "viiii"), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_install_runtime_cleanup(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[522])(y0_mono_callback(ARG(c, 0), "vii")); y0_tls_ctx = p; }
static void m_mono_install_unhandled_exception_hook(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[523])(y0_mono_callback(ARG(c, 0), "vii"), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_is_debugger_attached(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[524])()); y0_tls_ctx = p; }
static void m_mono_jit_aot_compiling(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[525])()); y0_tls_ctx = p; }
static void m_mono_jit_cleanup(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[526])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_jit_exec(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, int32_t, uint64_t))y0_mono_ptr[527])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_jit_info_get_code_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[528])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_jit_info_get_code_start(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[529])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_jit_info_get_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[530])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_jit_info_table_find(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[531])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_jit_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[532])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_jit_init_version(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[533])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_jit_init_version_for_test_only(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[534])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_jit_parse_options(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t, uint64_t))y0_mono_ptr[535])((int32_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_jit_set_aot_mode(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t))y0_mono_ptr[536])((int32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_jit_set_aot_only(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t))y0_mono_ptr[537])((int32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_jit_set_domain(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[538])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_jit_set_trace_options(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[539])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_jit_thread_attach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[540])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_ldstr(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint32_t))y0_mono_ptr[541])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_ldtoken(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint64_t, uint64_t))y0_mono_ptr[542])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_lls_find(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[543])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_lls_get_hazardous_pointer_with_mask(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, int32_t))y0_mono_ptr[544])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_lls_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[545])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_lls_insert(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[546])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_lls_remove(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[547])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_load_remote_field(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[548])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_load_remote_field_new(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[549])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_loader_save_bundled_library(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[550])((int32_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3)); y0_tls_ctx = p; }
static void m_mono_lock_free_alloc(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[551])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_lock_free_allocator_check_consistency(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[552])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_lock_free_allocator_init_allocator(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, int32_t))y0_mono_ptr[553])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_lock_free_allocator_init_size_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint32_t, uint32_t))y0_mono_ptr[554])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint32_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_lock_free_free(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[555])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_lock_free_queue_dequeue(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[556])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_lock_free_queue_enqueue(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[557])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_lock_free_queue_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[558])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_lock_free_queue_node_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, int32_t))y0_mono_ptr[559])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_lock_free_queue_node_unpoison(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[560])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_locks_dump(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t))y0_mono_ptr[561])((int32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_lookup_icall_symbol(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[562])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_lookup_internal_call(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[563])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_lookup_pinvoke_call(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[564])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_main(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(int32_t, uint64_t))y0_mono_ptr[565])((int32_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_marshal_ilgen_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[566])()); y0_tls_ctx = p; }
static void m_mono_marshal_set_last_error(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[567])()); y0_tls_ctx = p; }
static void m_mono_marshal_string_to_utf16(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[568])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_md5_final(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint8_t))y0_mono_ptr[569])((uint64_t)ARG(c, 0), (uint8_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_md5_get_digest(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, int32_t, uint8_t))y0_mono_ptr[570])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1), (uint8_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_md5_get_digest_from_file(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint8_t))y0_mono_ptr[571])((uint64_t)ARG(c, 0), (uint8_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_md5_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[572])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_md5_update(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint32_t))y0_mono_ptr[573])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint32_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_mem_account_register_counters(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[574])(); y0_tls_ctx = p; }
static void m_mono_mem_account_type_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[575])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_mempool_alloc(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[576])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_mempool_alloc0(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[577])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_mempool_contains_addr(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[578])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_mempool_destroy(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[579])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_mempool_foreach_block(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[580])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "viii"), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_mempool_get_allocated(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[581])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_mempool_invalidate(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[582])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_mempool_new(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[583])()); y0_tls_ctx = p; }
static void m_mono_mempool_new_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(int32_t))y0_mono_ptr[584])((int32_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_mempool_stats(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[585])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_mempool_strdup(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[586])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_metadata_blob_heap(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[587])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_metadata_cleanup(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[588])(); y0_tls_ctx = p; }
static void m_mono_metadata_compute_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, int32_t, uint64_t))y0_mono_ptr[589])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_metadata_custom_attrs_from_index(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint32_t))y0_mono_ptr[590])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_metadata_declsec_from_index(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint32_t))y0_mono_ptr[591])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_metadata_decode_blob_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint64_t))y0_mono_ptr[592])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_metadata_decode_row(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, int32_t, uint64_t, int32_t))y0_mono_ptr[593])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1), (uint64_t)ARG(c, 2), (int32_t)ARG(c, 3)); y0_tls_ctx = p; }
static void m_mono_metadata_decode_row_col(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, int32_t, uint32_t))y0_mono_ptr[594])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1), (uint32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_metadata_decode_signed_value(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[595])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_metadata_decode_table_row(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, int32_t, int32_t, uint64_t, int32_t))y0_mono_ptr[596])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1), (int32_t)ARG(c, 2), (uint64_t)ARG(c, 3), (int32_t)ARG(c, 4)); y0_tls_ctx = p; }
static void m_mono_metadata_decode_table_row_col(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, int32_t, int32_t, uint32_t))y0_mono_ptr[597])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1), (int32_t)ARG(c, 2), (uint32_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_metadata_decode_value(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint64_t))y0_mono_ptr[598])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_metadata_encode_value(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint32_t, uint64_t, uint64_t))y0_mono_ptr[599])((uint32_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_metadata_events_from_typedef(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint32_t, uint64_t))y0_mono_ptr[600])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_metadata_field_info(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint32_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[601])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3), (uint64_t)ARG(c, 4)); y0_tls_ctx = p; }
static void m_mono_metadata_field_info_with_mempool(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint32_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[602])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3), (uint64_t)ARG(c, 4)); y0_tls_ctx = p; }
static void m_mono_metadata_free_array(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[603])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_metadata_free_inflated_signature(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[604])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_metadata_free_marshal_spec(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[605])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_metadata_free_method_signature(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[606])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_metadata_free_mh(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[607])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_metadata_free_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[608])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_metadata_generic_class_foreach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[609])(y0_mono_callback(ARG(c, 0), "vii"), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_metadata_generic_class_is_valuetype(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[610])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_metadata_get_constant_index(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint32_t, uint32_t))y0_mono_ptr[611])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_metadata_get_generic_param_row(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint32_t, uint64_t))y0_mono_ptr[612])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_metadata_get_inflated_signature(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[613])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_metadata_get_marshal_info(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, int32_t))y0_mono_ptr[614])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (int32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_metadata_guid_heap(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[615])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_metadata_implmap_from_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint32_t))y0_mono_ptr[616])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_metadata_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[617])(); y0_tls_ctx = p; }
static void m_mono_metadata_interfaces_from_typedef(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint64_t))y0_mono_ptr[618])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_metadata_load_generic_param_constraints_checked(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint32_t, uint64_t, uint64_t))y0_mono_ptr[619])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_metadata_load_generic_params(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint64_t, uint64_t))y0_mono_ptr[620])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_metadata_locate(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int32_t, int32_t))y0_mono_ptr[621])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1), (int32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_metadata_locate_token(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[622])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_metadata_methods_from_event(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint32_t, uint64_t))y0_mono_ptr[623])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_metadata_methods_from_property(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint32_t, uint64_t))y0_mono_ptr[624])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_metadata_nested_in_typedef(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint32_t))y0_mono_ptr[625])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_metadata_nesting_typedef(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint32_t, uint32_t))y0_mono_ptr[626])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_metadata_packing_from_typedef(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint32_t, uint64_t, uint64_t))y0_mono_ptr[627])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_metadata_parse_array(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[628])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_metadata_parse_custom_mod(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[629])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_metadata_parse_field_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int16_t, uint64_t, uint64_t))y0_mono_ptr[630])((uint64_t)ARG(c, 0), (int16_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_metadata_parse_marshal_spec(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[631])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_metadata_parse_method_signature(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int32_t, uint64_t, uint64_t))y0_mono_ptr[632])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_metadata_parse_method_signature_full(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, int32_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[633])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2), (uint64_t)ARG(c, 3), (uint64_t)ARG(c, 4), (uint64_t)ARG(c, 5))); y0_tls_ctx = p; }
static void m_mono_metadata_parse_mh(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[634])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_metadata_parse_mh_full(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[635])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_metadata_parse_param(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[636])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_metadata_parse_signature(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[637])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_metadata_parse_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int32_t, int16_t, uint64_t, uint64_t))y0_mono_ptr[638])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1), (int16_t)ARG(c, 2), (uint64_t)ARG(c, 3), (uint64_t)ARG(c, 4))); y0_tls_ctx = p; }
static void m_mono_metadata_parse_typedef_or_ref(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[639])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_metadata_properties_from_typedef(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint32_t, uint64_t))y0_mono_ptr[640])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_metadata_signature_alloc(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[641])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_metadata_signature_dup(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[642])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_metadata_signature_equal(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[643])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_metadata_string_heap(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[644])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_metadata_token_from_dor(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint32_t))y0_mono_ptr[645])((uint32_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_metadata_translate_token_index(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, int32_t, uint32_t))y0_mono_ptr[646])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1), (uint32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_metadata_type_equal(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[647])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_metadata_type_hash(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[648])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_metadata_typedef_from_field(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint32_t))y0_mono_ptr[649])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_metadata_typedef_from_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint32_t))y0_mono_ptr[650])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_metadata_user_string(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[651])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_method_body_get_object(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[652])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_method_builder_ilgen_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[653])()); y0_tls_ctx = p; }
static void m_mono_method_can_access_field(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[654])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_method_can_access_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[655])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_method_desc_free(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[656])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_method_desc_from_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[657])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_method_desc_full_match(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[658])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_method_desc_is_full(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[659])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_method_desc_match(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[660])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_method_desc_new(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int32_t))y0_mono_ptr[661])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_method_desc_search_in_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[662])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_method_desc_search_in_image(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[663])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_method_full_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int32_t))y0_mono_ptr[664])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_method_get_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[665])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_method_get_context(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[666])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_method_get_flags(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint64_t))y0_mono_ptr[667])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_method_get_full_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[668])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_method_get_generic_container(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[669])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_method_get_header(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[670])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_method_get_header_checked(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[671])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_method_get_index(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[672])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_method_get_last_managed(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[673])()); y0_tls_ctx = p; }
static void m_mono_method_get_marshal_info(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[674])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_method_get_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[675])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_method_get_object(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[676])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_method_get_param_names(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[677])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_method_get_param_token(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, int32_t))y0_mono_ptr[678])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_method_get_reflection_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[679])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_method_get_signature(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint32_t))y0_mono_ptr[680])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_method_get_signature_full(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint32_t, uint64_t))y0_mono_ptr[681])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint32_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_method_get_token(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[682])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_method_get_unmanaged_thunk(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[683])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_method_has_marshal_info(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[684])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_method_header_get_clauses(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[685])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_method_header_get_code(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[686])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_method_header_get_locals(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[687])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_method_header_get_num_clauses(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[688])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_method_print_code(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[689])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_method_signature(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[690])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_method_signature_checked_slow(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[691])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_method_signature_internal_slow(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[692])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_method_verify(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int32_t))y0_mono_ptr[693])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_mlist_alloc(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[694])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_mlist_append(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[695])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_mlist_get_data(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[696])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_mlist_last(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[697])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_mlist_length(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[698])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_mlist_next(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[699])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_mlist_prepend(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[700])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_mlist_remove_item(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[701])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_mlist_set_data(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[702])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_mlist_set_next(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[703])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_module_file_get_object(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, int32_t))y0_mono_ptr[704])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_module_get_object(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[705])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_monitor_enter(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[706])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_monitor_enter_v4(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[707])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_monitor_exit(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[708])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_monitor_try_enter(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint32_t))y0_mono_ptr[709])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_mprotect(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, int32_t))y0_mono_ptr[710])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_native_getrootdir(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[711])()); y0_tls_ctx = p; }
static void m_mono_native_thread_create(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[712])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_native_thread_id_equals(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint32_t, uint32_t))y0_mono_ptr[713])((uint32_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_native_thread_id_get(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(void))y0_mono_ptr[714])()); y0_tls_ctx = p; }
static void m_mono_native_thread_join(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint32_t))y0_mono_ptr[715])((uint32_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_native_thread_set_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint32_t, uint64_t))y0_mono_ptr[716])((uint32_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_object_castclass_mbyref(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[717])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_object_clone(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[718])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_object_describe(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[719])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_object_describe_fields(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[720])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_object_get_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[721])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_object_get_domain(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[722])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_object_get_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[723])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_object_get_size_internal(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[724])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_object_get_virtual_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[725])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_object_get_vtable(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[726])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_object_get_vtable_internal(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[727])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_object_hash(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[728])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_object_isinst(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[729])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_object_isinst_mbyref(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[730])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_object_new(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[731])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_object_new_alloc_specific(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[732])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_object_new_fast(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[733])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_object_new_from_token(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint32_t))y0_mono_ptr[734])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_object_new_specific(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[735])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_object_to_string(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[736])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_object_unbox(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[737])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_opcode_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(int32_t))y0_mono_ptr[738])((int32_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_opcode_value(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[739])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_os_event_destroy(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[740])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_os_event_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, int32_t))y0_mono_ptr[741])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_os_event_reset(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[742])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_os_event_set(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[743])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_os_event_wait_multiple(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, int32_t, uint32_t, int32_t))y0_mono_ptr[744])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2), (uint32_t)ARG(c, 3), (int32_t)ARG(c, 4))); y0_tls_ctx = p; }
static void m_mono_os_event_wait_one(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint32_t, int32_t))y0_mono_ptr[745])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (int32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_pagesize(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[746])()); y0_tls_ctx = p; }
static void m_mono_param_get_objects(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[747])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_parse_default_optimizations(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[748])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_parse_env_options(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[749])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_parse_options_from(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[750])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_path_canonicalize(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[751])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_path_resolve_symlinks(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[752])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_pe_file_open(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[753])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_perfcounter_foreach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[754])(y0_mono_callback(ARG(c, 0), "iiiiii"), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_perfcounters_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[755])(); y0_tls_ctx = p; }
static void m_mono_personality(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[756])(); y0_tls_ctx = p; }
static void m_mono_pmip(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[757])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_poll(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint32_t, int32_t))y0_mono_ptr[758])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (int32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_ppdb_get_signature(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[759])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3), (uint64_t)ARG(c, 4))); y0_tls_ctx = p; }
static void m_mono_print_method_from_ip(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[760])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_print_thread_dump(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[761])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_print_thread_dump_from_ctx(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[762])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_print_unhandled_exception(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[763])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_profiler_call_context_free_buffer(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[764])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_profiler_call_context_get_argument(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[765])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_profiler_call_context_get_local(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[766])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_profiler_call_context_get_result(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[767])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_profiler_call_context_get_this(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[768])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_profiler_create(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[769])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_profiler_enable_allocations(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[770])()); y0_tls_ctx = p; }
static void m_mono_profiler_enable_call_context_introspection(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[771])()); y0_tls_ctx = p; }
static void m_mono_profiler_enable_clauses(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[772])()); y0_tls_ctx = p; }
static void m_mono_profiler_enable_coverage(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[773])()); y0_tls_ctx = p; }
static void m_mono_profiler_enable_sampling(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[774])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_profiler_get_all_coverage_data(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[775])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "vii"))); y0_tls_ctx = p; }
static void m_mono_profiler_get_coverage_data(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[776])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), y0_mono_callback(ARG(c, 2), "vii"))); y0_tls_ctx = p; }
static void m_mono_profiler_get_sample_mode(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[777])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_profiler_install(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[778])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "vi"))); y0_tls_ctx = p; }
static void m_mono_profiler_install_allocation(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[779])(y0_mono_callback(ARG(c, 0), "viii"))); y0_tls_ctx = p; }
static void m_mono_profiler_install_enter_leave(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[780])(y0_mono_callback(ARG(c, 0), "vii"), y0_mono_callback(ARG(c, 1), "vii"))); y0_tls_ctx = p; }
static void m_mono_profiler_install_exception(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[781])(y0_mono_callback(ARG(c, 0), "vii"), y0_mono_callback(ARG(c, 1), "vii"), y0_mono_callback(ARG(c, 2), "viiii"))); y0_tls_ctx = p; }
static void m_mono_profiler_install_gc(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[782])(y0_mono_callback(ARG(c, 0), "viii"), y0_mono_callback(ARG(c, 1), "vii"))); y0_tls_ctx = p; }
static void m_mono_profiler_install_jit_end(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[783])(y0_mono_callback(ARG(c, 0), "viiii"))); y0_tls_ctx = p; }
static void m_mono_profiler_install_thread(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[784])(y0_mono_callback(ARG(c, 0), "vii"), y0_mono_callback(ARG(c, 1), "vii"))); y0_tls_ctx = p; }
static void m_mono_profiler_load(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[785])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_profiler_reset_all_coverage(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[786])(); y0_tls_ctx = p; }
static void m_mono_profiler_reset_coverage(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[787])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_profiler_set_call_instrumentation_filter_callback(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[788])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "iii")); y0_tls_ctx = p; }
static void m_mono_profiler_set_cleanup_callback(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[789])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "vi")); y0_tls_ctx = p; }
static void m_mono_profiler_set_coverage_filter_callback(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[790])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "iii")); y0_tls_ctx = p; }
static void m_mono_profiler_set_events(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(int32_t))y0_mono_ptr[791])((int32_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_profiler_set_sample_mode(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, int32_t, uint32_t))y0_mono_ptr[792])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1), (uint32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_property_get_flags(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[793])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_property_get_get_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[794])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_property_get_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[795])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_property_get_object(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[796])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_property_get_parent(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[797])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_property_get_set_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[798])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_property_get_value(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[799])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_property_hash_destroy(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[800])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_property_hash_insert(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint32_t, uint64_t))y0_mono_ptr[801])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint32_t)ARG(c, 2), (uint64_t)ARG(c, 3)); y0_tls_ctx = p; }
static void m_mono_property_hash_lookup(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint32_t))y0_mono_ptr[802])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_property_hash_new(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[803])()); y0_tls_ctx = p; }
static void m_mono_property_hash_remove_object(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[804])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_property_set_value(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[805])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3)); y0_tls_ctx = p; }
static void m_mono_ptr_class_get(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[806])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_raise_exception(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[807])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_reflection_assembly_get_assembly(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[808])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_reflection_free_type_info(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[809])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_reflection_get_custom_attrs(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[810])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_reflection_get_custom_attrs_blob(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[811])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3), (uint64_t)ARG(c, 4), (uint64_t)ARG(c, 5), (uint64_t)ARG(c, 6))); y0_tls_ctx = p; }
static void m_mono_reflection_get_custom_attrs_by_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[812])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_reflection_get_custom_attrs_data(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[813])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_reflection_get_custom_attrs_info(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[814])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_reflection_get_token(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[815])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_reflection_get_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, int32_t, uint64_t))y0_mono_ptr[816])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_reflection_parse_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[817])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_reflection_type_from_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[818])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_reflection_type_get_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[819])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_register_bundled_assemblies(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[820])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_register_bundled_satellite_assemblies(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[821])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_register_config_for_assembly(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[822])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_register_machine_config(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[823])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_register_symfile_for_assembly(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, int32_t))y0_mono_ptr[824])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_regression_test_step(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(int32_t, uint64_t, uint64_t))y0_mono_ptr[825])((int32_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_reraise_exception(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[826])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_runtime_class_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[827])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_runtime_cleanup(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[828])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_runtime_delegate_invoke(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[829])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_runtime_exec_main(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[830])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_runtime_exec_managed_code(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[831])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "vi"), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_runtime_get_aotid(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[832])()); y0_tls_ctx = p; }
static void m_mono_runtime_get_main_args(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[833])()); y0_tls_ctx = p; }
static void m_mono_runtime_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[834])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "viii"), y0_mono_callback(ARG(c, 2), "vii")); y0_tls_ctx = p; }
static void m_mono_runtime_invoke(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[835])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_runtime_invoke_array(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[836])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_runtime_is_shutting_down(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[837])()); y0_tls_ctx = p; }
static void m_mono_runtime_object_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[838])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_runtime_quit(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[839])(); y0_tls_ctx = p; }
static void m_mono_runtime_resource_check_limit(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t, uint64_t))y0_mono_ptr[840])((int32_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_runtime_resource_limit(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(int32_t, uint64_t, uint64_t))y0_mono_ptr[841])((int32_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_runtime_resource_set_callback(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[842])(y0_mono_callback(ARG(c, 0), "viii")); y0_tls_ctx = p; }
static void m_mono_runtime_run_main(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, int32_t, uint64_t, uint64_t))y0_mono_ptr[843])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_runtime_set_main_args(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(int32_t, uint64_t))y0_mono_ptr[844])((int32_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_runtime_set_pending_exception(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, int32_t))y0_mono_ptr[845])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_runtime_set_shutting_down(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[846])(); y0_tls_ctx = p; }
static void m_mono_runtime_try_invoke(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[847])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3), (uint64_t)ARG(c, 4))); y0_tls_ctx = p; }
static void m_mono_runtime_unhandled_exception_policy_set(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(int32_t))y0_mono_ptr[848])((int32_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_security_core_clr_get_options(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[849])()); y0_tls_ctx = p; }
static void m_mono_security_core_clr_require_elevated_permissions(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[850])()); y0_tls_ctx = p; }
static void m_mono_security_core_clr_set_options(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t))y0_mono_ptr[851])((int32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_security_enable_core_clr(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[852])(); y0_tls_ctx = p; }
static void m_mono_security_set_core_clr_platform_callback(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[853])(y0_mono_callback(ARG(c, 0), "ii")); y0_tls_ctx = p; }
static void m_mono_security_set_mode(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(int32_t))y0_mono_ptr[854])((int32_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_set_allocator_vtable(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[855])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_set_assemblies_path(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[856])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
void m_mono_set_assemblies_path_null_separated(y0_ctx* c);
static void m_mono_set_break_policy(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[858])(y0_mono_callback(ARG(c, 0), "ii")); y0_tls_ctx = p; }
static void m_mono_set_config_dir(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[859])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_set_crash_chaining(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t))y0_mono_ptr[860])((int32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_set_defaults(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t, uint32_t))y0_mono_ptr[861])((int32_t)ARG(c, 0), (uint32_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_set_dirs(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[862])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_set_find_plugin_callback(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[863])(y0_mono_callback(ARG(c, 0), "ii")); y0_tls_ctx = p; }
static void m_mono_set_ignore_version_and_key_when_finding_assemblies_already_loaded(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t))y0_mono_ptr[864])((int32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_set_is_debugger_attached(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t))y0_mono_ptr[865])((int32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_set_rootdir(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[866])(); y0_tls_ctx = p; }
static void m_mono_set_signal_chaining(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t))y0_mono_ptr[867])((int32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_set_use_llvm(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t))y0_mono_ptr[868])((int32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_setmmapjit(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t))y0_mono_ptr[869])((int32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_sha1_final(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint8_t))y0_mono_ptr[870])((uint64_t)ARG(c, 0), (uint8_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_sha1_get_digest(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, int32_t, uint64_t))y0_mono_ptr[871])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_sha1_get_digest_from_file(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[872])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_sha1_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[873])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_sha1_update(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint32_t))y0_mono_ptr[874])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint32_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_shared_area(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[875])()); y0_tls_ctx = p; }
static void m_mono_shared_area_for_pid(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[876])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_shared_area_instances(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, int32_t))y0_mono_ptr[877])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_shared_area_remove(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[878])(); y0_tls_ctx = p; }
static void m_mono_shared_area_unload(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[879])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_signature_explicit_this(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[880])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_signature_full_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[881])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_signature_get_call_conv(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[882])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_signature_get_desc(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int32_t))y0_mono_ptr[883])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_signature_get_param_count(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[884])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_signature_get_params(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[885])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_signature_get_return_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[886])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_signature_hash(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[887])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_signature_is_instance(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[888])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_signature_param_is_out(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, int32_t))y0_mono_ptr[889])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_signature_vararg_start(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[890])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_stack_walk(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[891])(y0_mono_callback(ARG(c, 0), "iiiiii"), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_stack_walk_async_safe(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[892])(y0_mono_callback(ARG(c, 0), "iiiiii"), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_stack_walk_no_il(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[893])(y0_mono_callback(ARG(c, 0), "iiiiii"), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_store_remote_field(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[894])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3)); y0_tls_ctx = p; }
static void m_mono_store_remote_field_new(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[895])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3)); y0_tls_ctx = p; }
static void m_mono_string_chars(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[896])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_string_empty(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[897])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_string_empty_wrapper(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[898])()); y0_tls_ctx = p; }
static void m_mono_string_equal(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[899])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_string_from_bstr(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[900])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_string_from_utf16(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[901])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_string_from_utf32(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[902])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_string_hash(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[903])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_string_intern(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[904])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_string_is_interned(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[905])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_string_length(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[906])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_string_new(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[907])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_string_new_checked(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[908])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_string_new_len(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint32_t))y0_mono_ptr[909])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_string_new_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, int32_t))y0_mono_ptr[910])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_string_new_utf16(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, int32_t))y0_mono_ptr[911])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_string_new_utf32(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, int32_t))y0_mono_ptr[912])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_string_new_wrapper(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[913])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_string_to_utf16(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[914])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_string_to_utf32(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[915])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_string_to_utf8(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[916])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_string_to_utf8_checked(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[917])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_stringify_assembly_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[918])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_table_info_get_rows(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[919])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_thread_attach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[920])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_thread_cleanup(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[921])(); y0_tls_ctx = p; }
static void m_mono_thread_create(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[922])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_thread_current(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[923])()); y0_tls_ctx = p; }
static void m_mono_thread_detach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[924])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_thread_detach_if_exiting(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[925])()); y0_tls_ctx = p; }
static void m_mono_thread_exit(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[926])(); y0_tls_ctx = p; }
static void m_mono_thread_get_coop_aware(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[927])()); y0_tls_ctx = p; }
static void m_mono_thread_get_main(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[928])()); y0_tls_ctx = p; }
static void m_mono_thread_get_managed_id(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[929])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_thread_get_name_utf8(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[930])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_thread_get_undeniable_exception(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[931])()); y0_tls_ctx = p; }
static void m_mono_thread_has_sufficient_execution_stack(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[932])()); y0_tls_ctx = p; }
static void m_mono_thread_hazardous_queue_free(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[933])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "vi")); y0_tls_ctx = p; }
static void m_mono_thread_hazardous_try_free(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[934])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "vi"))); y0_tls_ctx = p; }
static void m_mono_thread_hazardous_try_free_all(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[935])(); y0_tls_ctx = p; }
static void m_mono_thread_info_attach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[936])()); y0_tls_ctx = p; }
static void m_mono_thread_info_current_unchecked(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[937])()); y0_tls_ctx = p; }
static void m_mono_thread_info_detach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[938])(); y0_tls_ctx = p; }
static void m_mono_thread_info_get_flags(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[939])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_thread_info_get_small_id(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[940])()); y0_tls_ctx = p; }
static void m_mono_thread_info_get_tools_data(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[941])()); y0_tls_ctx = p; }
static void m_mono_thread_info_install_interrupt(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[942])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_thread_info_register_small_id(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[943])()); y0_tls_ctx = p; }
static void m_mono_thread_info_set_flags(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t))y0_mono_ptr[944])((int32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_thread_info_set_tools_data(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[945])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_thread_info_uninstall_interrupt(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[946])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_thread_info_yield(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[947])()); y0_tls_ctx = p; }
static void m_mono_thread_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[948])(y0_mono_callback(ARG(c, 0), "viii"), y0_mono_callback(ARG(c, 1), "vii")); y0_tls_ctx = p; }
static void m_mono_thread_internal_attach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[949])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_thread_internal_current(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[950])()); y0_tls_ctx = p; }
static void m_mono_thread_internal_detach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[951])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_thread_is_foreign(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[952])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_thread_manage(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[953])(); y0_tls_ctx = p; }
static void m_mono_thread_new_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[954])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_thread_pool_cleanup(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[955])(); y0_tls_ctx = p; }
static void m_mono_thread_pop_appdomain_ref(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[956])()); y0_tls_ctx = p; }
static void m_mono_thread_push_appdomain_ref(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[957])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_thread_set_coop_aware(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[958])(); y0_tls_ctx = p; }
static void m_mono_thread_set_main(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[959])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_thread_set_manage_callback(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[960])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "ii")); y0_tls_ctx = p; }
static void m_mono_thread_set_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t, uint64_t, int32_t, uint64_t))y0_mono_ptr[961])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3), (int32_t)ARG(c, 4), (uint64_t)ARG(c, 5)); y0_tls_ctx = p; }
static void m_mono_thread_stop(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[962])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_thread_suspend_all_other_threads(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[963])(); y0_tls_ctx = p; }
static void m_mono_threads_assert_gc_safe_region(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[964])(); y0_tls_ctx = p; }
static void m_mono_threads_assert_gc_unsafe_region(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[965])(); y0_tls_ctx = p; }
static void m_mono_threads_attach_coop(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[966])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_threads_attach_tools_thread(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[967])(); y0_tls_ctx = p; }
static void m_mono_threads_detach_coop(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[968])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_threads_enter_gc_safe_region(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[969])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_threads_enter_gc_safe_region_internal(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[970])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_threads_enter_gc_safe_region_unbalanced(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[971])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_threads_enter_gc_safe_region_with_info(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[972])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_threads_enter_gc_unsafe_region(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[973])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_threads_enter_gc_unsafe_region_unbalanced(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[974])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_threads_enter_gc_unsafe_region_with_info(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[975])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_threads_exit_gc_safe_region(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[976])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_threads_exit_gc_safe_region_internal(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[977])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_threads_exit_gc_safe_region_unbalanced(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[978])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_threads_exit_gc_unsafe_region(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[979])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_threads_exit_gc_unsafe_region_internal(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[980])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_threads_exit_gc_unsafe_region_unbalanced(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[981])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_threads_get_default_stacksize(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(void))y0_mono_ptr[982])()); y0_tls_ctx = p; }
static void m_mono_threads_request_thread_dump(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[983])(); y0_tls_ctx = p; }
static void m_mono_threads_set_default_stacksize(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint32_t))y0_mono_ptr[984])((uint32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_threads_set_shutting_down(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[985])()); y0_tls_ctx = p; }
static void m_mono_trace_init(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[986])()); y0_tls_ctx = p; }
static void m_mono_trace_set_level_string(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[987])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_trace_set_log_handler(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[988])(y0_mono_callback(ARG(c, 0), "viiiii"), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_trace_set_mask_string(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[989])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_trace_set_print_handler(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[990])(y0_mono_callback(ARG(c, 0), "vii")); y0_tls_ctx = p; }
static void m_mono_trace_set_printerr_handler(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[991])(y0_mono_callback(ARG(c, 0), "vii")); y0_tls_ctx = p; }
static void m_mono_tracev_inner(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t, int32_t, uint64_t, uint64_t))y0_mono_ptr[992])((int32_t)ARG(c, 0), (int32_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3)); y0_tls_ctx = p; }
static void m_mono_type_create_from_typespec(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[993])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_type_full_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[994])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_type_generic_inst_is_valuetype(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[995])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_type_get_array_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[996])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_type_get_attrs(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[997])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_type_get_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[998])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_type_get_desc(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, int32_t))y0_mono_ptr[999])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_type_get_modifiers(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[1000])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_type_get_name(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[1001])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_type_get_name_full(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[1002])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_type_get_object(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[1003])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_type_get_ptr_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[1004])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_type_get_signature(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[1005])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_type_get_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[1006])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_type_get_underlying_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[1007])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_type_is_byref(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[1008])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_type_is_generic_parameter(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[1009])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_type_is_pointer(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[1010])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_type_is_primitive(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[1011])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_type_is_reference(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[1012])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_type_is_struct(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[1013])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_type_is_valid_enum_basetype(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[1014])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_type_is_void(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[1015])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_type_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[1016])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_type_stack_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t))y0_mono_ptr[1017])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_type_to_unmanaged(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t, uint64_t, int32_t, int32_t, uint64_t))y0_mono_ptr[1018])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2), (int32_t)ARG(c, 3), (uint64_t)ARG(c, 4))); y0_tls_ctx = p; }
static void m_mono_unhandled_exception(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[1019])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_unicode_from_external(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[1020])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_unicode_to_external(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[1021])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_unity_alloc(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[1022])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_unity_allocation_granularity(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(void))y0_mono_ptr[1023])()); y0_tls_ctx = p; }
static void m_mono_unity_array_new_2d(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[1024])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_unity_array_new_3d(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[1025])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3), (uint64_t)ARG(c, 4))); y0_tls_ctx = p; }
static void m_mono_unity_array_object_header_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(void))y0_mono_ptr[1026])()); y0_tls_ctx = p; }
static void m_mono_unity_assembly_mempool_chunk_foreach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[1027])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "vii"), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_unity_backtrace_from_context(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, int32_t))y0_mono_ptr[1028])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_unity_capture_memory_snapshot(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[1029])()); y0_tls_ctx = p; }
static void m_mono_unity_class_field_is_literal(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[1030])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_unity_class_for_each(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[1031])(y0_mono_callback(ARG(c, 0), "vii"), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_unity_class_get(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[1032])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_unity_class_get_checked(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint64_t))y0_mono_ptr[1033])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_unity_class_get_data_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[1034])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_unity_class_get_generic_argument_at(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[1035])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_unity_class_get_generic_argument_count(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[1036])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_unity_class_get_generic_parameter_at(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t))y0_mono_ptr[1037])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_unity_class_get_generic_parameter_count(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[1038])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_unity_class_get_generic_type_definition(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[1039])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_unity_class_has_failure(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[1040])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_unity_class_is_abstract(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[1041])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_unity_class_is_inited(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[1042])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_unity_class_is_interface(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[1043])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_unity_class_is_open_constructed_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[1044])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_unity_class_try_get_vtable(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[1045])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_unity_custom_attrs_construct(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t))y0_mono_ptr[1046])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1))); y0_tls_ctx = p; }
static void m_mono_unity_domain_mempool_chunk_foreach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[1047])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "vii"), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_unity_domain_set_config(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[1048])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_unity_domain_unload(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[1049])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "vi")); y0_tls_ctx = p; }
static void m_mono_unity_error_convert_to_exception(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[1050])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_unity_field_from_token_checked(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[1051])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3), (uint64_t)ARG(c, 4))); y0_tls_ctx = p; }
static void m_mono_unity_free_captured_memory_snapshot(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[1052])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_unity_g_free(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[1053])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_unity_gc_disable(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[1054])(); y0_tls_ctx = p; }
static void m_mono_unity_gc_enable(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[1055])(); y0_tls_ctx = p; }
static void m_mono_unity_gc_handles_foreach_get_target(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[1056])(y0_mono_callback(ARG(c, 0), "vii"), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_unity_gc_heap_foreach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[1057])(y0_mono_callback(ARG(c, 0), "vii"), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_unity_gc_is_disabled(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[1058])()); y0_tls_ctx = p; }
static void m_mono_unity_gc_set_mode(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t))y0_mono_ptr[1059])((int32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_unity_get_data_dir(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[1060])()); y0_tls_ctx = p; }
static void m_mono_unity_get_method_checked(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[1061])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3), (uint64_t)ARG(c, 4))); y0_tls_ctx = p; }
static void m_mono_unity_get_unitytls_interface(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[1062])()); y0_tls_ctx = p; }
static void m_mono_unity_heap_validation_from_statics(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[1063])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_unity_image_set_mempool_chunk_foreach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[1064])(y0_mono_callback(ARG(c, 0), "vii"), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_unity_install_memory_callbacks(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[1065])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_unity_install_unitytls_interface(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[1066])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_unity_jit_cleanup(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[1067])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_unity_liveness_allocate_struct(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint32_t, uint64_t, uint64_t, uint64_t))y0_mono_ptr[1068])((uint64_t)ARG(c, 0), (uint32_t)ARG(c, 1), y0_mono_callback(ARG(c, 2), "viii"), (uint64_t)ARG(c, 3), y0_mono_callback(ARG(c, 4), "iiii"))); y0_tls_ctx = p; }
static void m_mono_unity_liveness_calculation_from_root(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[1069])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_unity_liveness_calculation_from_statics(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[1070])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_unity_liveness_finalize(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[1071])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_unity_liveness_free_struct(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[1072])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_unity_loader_get_last_error_and_error_prepare_exception(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[1073])()); y0_tls_ctx = p; }
static void m_mono_unity_managed_callstack(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, int32_t, uint64_t))y0_mono_ptr[1074])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_unity_method_get_token(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(uint64_t))y0_mono_ptr[1075])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_unity_object_header_size(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(void))y0_mono_ptr[1076])()); y0_tls_ctx = p; }
static void m_mono_unity_offset_of_array_bounds_in_array_object_header(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(void))y0_mono_ptr[1077])()); y0_tls_ctx = p; }
static void m_mono_unity_offset_of_array_length_in_array_object_header(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint32_t (*)(void))y0_mono_ptr[1078])()); y0_tls_ctx = p; }
static void m_mono_unity_register_path_remapper(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[1079])(y0_mono_callback(ARG(c, 0), "iiii")); y0_tls_ctx = p; }
static void m_mono_unity_root_domain_mempool_chunk_foreach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[1080])(y0_mono_callback(ARG(c, 0), "vii"), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_unity_runtime_set_main_args(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t, uint64_t))y0_mono_ptr[1081])((int32_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_unity_set_data_dir(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[1082])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_unity_set_editor_logging_callback(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[1083])(y0_mono_callback(ARG(c, 0), "vi")); y0_tls_ctx = p; }
static void m_mono_unity_set_embeddinghostname(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[1084])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_unity_set_enable_handler_block_guards(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t))y0_mono_ptr[1085])((int32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_unity_set_vprintf_func(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[1086])(y0_mono_callback(ARG(c, 0), "iii")); y0_tls_ctx = p; }
static void m_mono_unity_socket_security_enabled_set(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(int32_t))y0_mono_ptr[1087])((int32_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_unity_start_gc_world(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[1088])(); y0_tls_ctx = p; }
static void m_mono_unity_stop_gc_world(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[1089])(); y0_tls_ctx = p; }
static void m_mono_unity_string_empty_wrapper(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[1090])()); y0_tls_ctx = p; }
static void m_mono_unity_thread_fast_attach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[1091])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_unity_thread_fast_detach(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(void))y0_mono_ptr[1092])(); y0_tls_ctx = p; }
static void m_mono_unity_type_get_name_full_chunked(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[1093])((uint64_t)ARG(c, 0), y0_mono_callback(ARG(c, 1), "vii"), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_unity_type_is_pointer_type(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[1094])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_unity_type_is_static(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[1095])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_unity_vtable_get_static_field_data(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[1096])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_upgrade_remote_class_wrapper(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[1097])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_utf8_from_external(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[1098])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_utf8_validate_and_len(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[1099])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_utf8_validate_and_len_with_bounds(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, long, uint64_t, uint64_t))y0_mono_ptr[1100])((uint64_t)ARG(c, 0), (long)(int32_t)ARG(c, 1), (uint64_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_validate_object_pointer(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[1101])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_validate_string_pointer(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t))y0_mono_ptr[1102])((uint64_t)ARG(c, 0)); y0_tls_ctx = p; }
static void m_mono_valloc(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, int32_t, uint64_t))y0_mono_ptr[1103])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_valloc_aligned(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, int32_t, uint64_t))y0_mono_ptr[1104])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (int32_t)ARG(c, 2), (uint64_t)ARG(c, 3))); y0_tls_ctx = p; }
static void m_mono_valloc_granule(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(void))y0_mono_ptr[1105])()); y0_tls_ctx = p; }
static void m_mono_value_box(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[1106])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_value_copy(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[1107])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_value_copy_array(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, int32_t, uint64_t, int32_t))y0_mono_ptr[1108])((uint64_t)ARG(c, 0), (int32_t)ARG(c, 1), (uint64_t)ARG(c, 2), (int32_t)ARG(c, 3)); y0_tls_ctx = p; }
static void m_mono_value_describe_fields(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[1109])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_mono_verifier_set_mode(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(int32_t))y0_mono_ptr[1110])((int32_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_verify_corlib(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(void))y0_mono_ptr[1111])()); y0_tls_ctx = p; }
static void m_mono_vfree(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[1112])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2))); y0_tls_ctx = p; }
static void m_mono_vtable_class(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[1113])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_vtable_class_internal(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[1114])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_vtable_domain(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[1115])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_vtable_domain_internal(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[1116])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_vtable_get_static_field_data(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[1117])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_mono_win32_compat_CopyMemory(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[1118])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_win32_compat_FillMemory(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint8_t))y0_mono_ptr[1119])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint8_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_win32_compat_MoveMemory(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t, uint64_t))y0_mono_ptr[1120])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1), (uint64_t)ARG(c, 2)); y0_tls_ctx = p; }
static void m_mono_win32_compat_ZeroMemory(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); ((void (*)(uint64_t, uint64_t))y0_mono_ptr[1121])((uint64_t)ARG(c, 0), (uint64_t)ARG(c, 1)); y0_tls_ctx = p; }
static void m_unity_mono_method_is_generic(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[1122])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_unity_mono_method_is_inflated(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)(int64_t)(int32_t)((int32_t (*)(uint64_t))y0_mono_ptr[1123])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }
static void m_unity_mono_reflection_method_get_method(y0_ctx* c) { y0_ctx* p = y0_mono_enter(c); RET(c, (uint64_t)((uint64_t (*)(uint64_t))y0_mono_ptr[1124])((uint64_t)ARG(c, 0))); y0_tls_ctx = p; }

void m_mono_gc_set_heap_validate_frequency(y0_ctx* c);
void m_mono_gc_set_heap_verifier_callback(y0_ctx* c);
void m_mono_unity_lock_dynamic_function_access_tables64(y0_ctx* c);
void m_mono_unity_unlock_dynamic_function_access_tables64(y0_ctx* c);
void* y0_mono_ptr[1129];
const char* const y0_mono_names[] = {
    "mono_add_internal_call",
    "mono_add_internal_call_internal",
    "mono_add_internal_call_with_flags",
    "mono_aot_register_module",
    "mono_array_addr_with_size",
    "mono_array_class_get",
    "mono_array_clone",
    "mono_array_element_size",
    "mono_array_length",
    "mono_array_new",
    "mono_array_new_full",
    "mono_array_new_specific",
    "mono_assemblies_cleanup",
    "mono_assemblies_init",
    "mono_assembly_addref",
    "mono_assembly_close",
    "mono_assembly_fill_assembly_name",
    "mono_assembly_foreach",
    "mono_assembly_get_assemblyref",
    "mono_assembly_get_image",
    "mono_assembly_get_image_internal",
    "mono_assembly_get_main",
    "mono_assembly_get_name",
    "mono_assembly_get_name_internal",
    "mono_assembly_get_object",
    "mono_assembly_getrootdir",
    "mono_assembly_invoke_load_hook",
    "mono_assembly_invoke_search_hook",
    "mono_assembly_load",
    "mono_assembly_load_from",
    "mono_assembly_load_from_full",
    "mono_assembly_load_full",
    "mono_assembly_load_full_alc",
    "mono_assembly_load_module",
    "mono_assembly_load_module_checked",
    "mono_assembly_load_reference",
    "mono_assembly_load_references",
    "mono_assembly_load_with_partial_name",
    "mono_assembly_loaded",
    "mono_assembly_loaded_full",
    "mono_assembly_name_free",
    "mono_assembly_name_get_culture",
    "mono_assembly_name_get_name",
    "mono_assembly_name_get_pubkeytoken",
    "mono_assembly_name_get_version",
    "mono_assembly_name_new",
    "mono_assembly_name_parse",
    "mono_assembly_names_equal",
    "mono_assembly_open",
    "mono_assembly_open_full",
    "mono_assembly_set_main",
    "mono_assembly_setrootdir",
    "mono_bitset_alloc_size",
    "mono_bitset_clear",
    "mono_bitset_clear_all",
    "mono_bitset_clone",
    "mono_bitset_copyto",
    "mono_bitset_count",
    "mono_bitset_equal",
    "mono_bitset_find_first",
    "mono_bitset_find_first_unset",
    "mono_bitset_find_last",
    "mono_bitset_find_start",
    "mono_bitset_foreach",
    "mono_bitset_free",
    "mono_bitset_intersection",
    "mono_bitset_intersection_2",
    "mono_bitset_invert",
    "mono_bitset_mem_new",
    "mono_bitset_new",
    "mono_bitset_set",
    "mono_bitset_set_all",
    "mono_bitset_size",
    "mono_bitset_sub",
    "mono_bitset_test",
    "mono_bitset_test_bulk",
    "mono_bitset_union",
    "mono_bounded_array_class_get",
    "mono_callspec_cleanup",
    "mono_callspec_eval",
    "mono_callspec_eval_exception",
    "mono_callspec_parse",
    "mono_check_corlib_version",
    "mono_class_array_element_size",
    "mono_class_data_size",
    "mono_class_describe_statics",
    "mono_class_enum_basetype",
    "mono_class_from_generic_parameter",
    "mono_class_from_mono_type",
    "mono_class_from_mono_type_internal",
    "mono_class_from_name",
    "mono_class_from_name_case",
    "mono_class_from_typeref",
    "mono_class_from_typeref_checked",
    "mono_class_get",
    "mono_class_get_byref_type",
    "mono_class_get_checked",
    "mono_class_get_context",
    "mono_class_get_element_class",
    "mono_class_get_event_token",
    "mono_class_get_events",
    "mono_class_get_field",
    "mono_class_get_field_from_name",
    "mono_class_get_field_token",
    "mono_class_get_fields",
    "mono_class_get_flags",
    "mono_class_get_full",
    "mono_class_get_image",
    "mono_class_get_interfaces",
    "mono_class_get_method_from_name",
    "mono_class_get_method_from_name_flags",
    "mono_class_get_methods",
    "mono_class_get_name",
    "mono_class_get_namespace",
    "mono_class_get_nested_types",
    "mono_class_get_nesting_type",
    "mono_class_get_nullable_param",
    "mono_class_get_parent",
    "mono_class_get_properties",
    "mono_class_get_property_from_name",
    "mono_class_get_property_token",
    "mono_class_get_rank",
    "mono_class_get_type",
    "mono_class_get_type_token",
    "mono_class_get_userdata",
    "mono_class_get_userdata_offset",
    "mono_class_implements_interface",
    "mono_class_inflate_generic_method",
    "mono_class_inflate_generic_type",
    "mono_class_init",
    "mono_class_instance_size",
    "mono_class_interface_offset",
    "mono_class_is_assignable_from",
    "mono_class_is_blittable",
    "mono_class_is_delegate",
    "mono_class_is_enum",
    "mono_class_is_generic",
    "mono_class_is_inflated",
    "mono_class_is_nullable",
    "mono_class_is_subclass_of",
    "mono_class_is_valid_enum",
    "mono_class_is_valuetype",
    "mono_class_min_align",
    "mono_class_name_from_token",
    "mono_class_num_events",
    "mono_class_num_fields",
    "mono_class_num_methods",
    "mono_class_num_properties",
    "mono_class_set_userdata",
    "mono_class_value_size",
    "mono_class_vtable",
    "mono_cli_rva_image_map",
    "mono_compile_method",
    "mono_conc_hashtable_destroy",
    "mono_conc_hashtable_foreach",
    "mono_conc_hashtable_foreach_steal",
    "mono_conc_hashtable_insert",
    "mono_conc_hashtable_lookup",
    "mono_conc_hashtable_new",
    "mono_conc_hashtable_new_full",
    "mono_conc_hashtable_remove",
    "mono_config_cleanup",
    "mono_config_for_assembly",
    "mono_config_get_cpu",
    "mono_config_get_os",
    "mono_config_get_wordsize",
    "mono_config_is_server_mode",
    "mono_config_parse",
    "mono_config_parse_memory",
    "mono_config_set_server_mode",
    "mono_config_string_for_assembly_file",
    "mono_context_get",
    "mono_context_get_desc",
    "mono_context_get_domain_id",
    "mono_context_get_id",
    "mono_context_init",
    "mono_context_set",
    "mono_counter_get_name",
    "mono_counter_get_section",
    "mono_counter_get_size",
    "mono_counter_get_type",
    "mono_counter_get_unit",
    "mono_counter_get_variance",
    "mono_counters_cleanup",
    "mono_counters_dump",
    "mono_counters_enable",
    "mono_counters_foreach",
    "mono_counters_init",
    "mono_counters_on_register",
    "mono_counters_register",
    "mono_counters_register_with_size",
    "mono_counters_sample",
    "mono_cpu_count",
    "mono_create_new_bundled_satellite_assembly",
    "mono_custom_attrs_construct",
    "mono_custom_attrs_free",
    "mono_custom_attrs_from_assembly",
    "mono_custom_attrs_from_class",
    "mono_custom_attrs_from_event",
    "mono_custom_attrs_from_field",
    "mono_custom_attrs_from_index",
    "mono_custom_attrs_from_method",
    "mono_custom_attrs_from_param",
    "mono_custom_attrs_from_property",
    "mono_custom_attrs_get_attr",
    "mono_custom_attrs_get_attrs",
    "mono_custom_attrs_has_attr",
    "mono_dangerous_add_raw_internal_call",
    "mono_debug_add_delegate_trampoline",
    "mono_debug_add_method",
    "mono_debug_cleanup",
    "mono_debug_close_image",
    "mono_debug_close_mono_symbol_file",
    "mono_debug_domain_create",
    "mono_debug_domain_unload",
    "mono_debug_enabled",
    "mono_debug_find_method",
    "mono_debug_free_locals",
    "mono_debug_free_method_jit_info",
    "mono_debug_free_source_location",
    "mono_debug_get_handle",
    "mono_debug_il_offset_from_address",
    "mono_debug_init",
    "mono_debug_lookup_locals",
    "mono_debug_lookup_method",
    "mono_debug_lookup_method_addresses",
    "mono_debug_lookup_source_location",
    "mono_debug_lookup_source_location_by_il",
    "mono_debug_method_lookup_location",
    "mono_debug_open_image_from_memory",
    "mono_debug_open_mono_symbols",
    "mono_debug_print_stack_frame",
    "mono_debug_print_vars",
    "mono_debug_remove_method",
    "mono_debug_symfile_free_location",
    "mono_debug_symfile_is_loaded",
    "mono_debug_symfile_lookup_locals",
    "mono_debug_symfile_lookup_location",
    "mono_debug_symfile_lookup_method",
    "mono_debugger_agent_init",
    "mono_debugger_agent_parse_options",
    "mono_debugger_agent_register_transport",
    "mono_debugger_agent_transport_handshake",
    "mono_debugger_disconnect",
    "mono_debugger_get_generate_debug_info",
    "mono_debugger_insert_breakpoint",
    "mono_debugger_install_attach_detach_callback",
    "mono_debugger_method_has_breakpoint",
    "mono_debugger_run_finally",
    "mono_debugger_set_generate_debug_info",
    "mono_declsec_flags_from_assembly",
    "mono_declsec_flags_from_class",
    "mono_declsec_flags_from_method",
    "mono_declsec_get_assembly_action",
    "mono_declsec_get_class_action",
    "mono_declsec_get_demands",
    "mono_declsec_get_inheritdemands_class",
    "mono_declsec_get_inheritdemands_method",
    "mono_declsec_get_linkdemands",
    "mono_declsec_get_method_action",
    "mono_digest_get_public_token",
    "mono_disasm_code",
    "mono_disasm_code_one",
    "mono_dl_fallback_register",
    "mono_dl_fallback_unregister",
    "mono_dllmap_insert",
    "mono_domain_assembly_foreach",
    "mono_domain_assembly_open",
    "mono_domain_create",
    "mono_domain_create_appdomain",
    "mono_domain_ensure_entry_assembly",
    "mono_domain_finalize",
    "mono_domain_foreach",
    "mono_domain_free",
    "mono_domain_from_appdomain",
    "mono_domain_get",
    "mono_domain_get_by_id",
    "mono_domain_get_friendly_name",
    "mono_domain_get_id",
    "mono_domain_has_type_resolve",
    "mono_domain_is_unloading",
    "mono_domain_jit_foreach",
    "mono_domain_owns_vtable_slot",
    "mono_domain_set",
    "mono_domain_set_config",
    "mono_domain_set_internal",
    "mono_domain_try_type_resolve",
    "mono_domain_try_unload",
    "mono_domain_unload",
    "mono_ee_api_version",
    "mono_ee_interp_init",
    "mono_environment_exitcode_get",
    "mono_environment_exitcode_set",
    "mono_error_cleanup",
    "mono_error_get_error_code",
    "mono_error_get_message",
    "mono_error_init",
    "mono_error_init_flags",
    "mono_error_ok",
    "mono_escape_uri_string",
    "mono_event_get_add_method",
    "mono_event_get_flags",
    "mono_event_get_name",
    "mono_event_get_object",
    "mono_event_get_parent",
    "mono_event_get_raise_method",
    "mono_event_get_remove_method",
    "mono_exception_from_name",
    "mono_exception_from_name_domain",
    "mono_exception_from_name_msg",
    "mono_exception_from_name_two_strings",
    "mono_exception_from_token",
    "mono_exception_from_token_two_strings",
    "mono_exception_walk_trace",
    "mono_field_from_token",
    "mono_field_full_name",
    "mono_field_get_data",
    "mono_field_get_flags",
    "mono_field_get_name",
    "mono_field_get_object",
    "mono_field_get_offset",
    "mono_field_get_parent",
    "mono_field_get_type",
    "mono_field_get_value",
    "mono_field_get_value_object",
    "mono_field_set_value",
    "mono_field_static_get_value",
    "mono_field_static_set_value",
    "mono_file_map",
    "mono_file_map_close",
    "mono_file_map_error",
    "mono_file_map_fd",
    "mono_file_map_fileio",
    "mono_file_map_open",
    "mono_file_map_set_allocator",
    "mono_file_map_size",
    "mono_file_unmap",
    "mono_file_unmap_fileio",
    "mono_free",
    "mono_free_bstr",
    "mono_free_method",
    "mono_free_verify_list",
    "mono_g_hash_table_destroy",
    "mono_g_hash_table_find",
    "mono_g_hash_table_foreach",
    "mono_g_hash_table_foreach_remove",
    "mono_g_hash_table_insert",
    "mono_g_hash_table_lookup",
    "mono_g_hash_table_lookup_extended",
    "mono_g_hash_table_new_type",
    "mono_g_hash_table_print_stats",
    "mono_g_hash_table_remove",
    "mono_g_hash_table_replace",
    "mono_g_hash_table_size",
    "mono_gc_collect",
    "mono_gc_collect_a_little",
    "mono_gc_collection_count",
    "mono_gc_finalize_notify",
    "mono_gc_get_generation",
    "mono_gc_get_heap_size",
    "mono_gc_get_max_time_slice_ns",
    "mono_gc_get_used_size",
    "mono_gc_init_finalizer_thread",
    "mono_gc_invoke_finalizers",
    "mono_gc_is_incremental",
    "mono_gc_max_generation",
    "mono_gc_pending_finalizers",
    "mono_gc_reference_queue_add",
    "mono_gc_reference_queue_free",
    "mono_gc_reference_queue_new",
    "mono_gc_register_finalizer_callbacks",
    "mono_gc_register_root",
    "mono_gc_set_incremental",
    "mono_gc_set_max_time_slice_ns",
    "mono_gc_start_incremental_collection",
    "mono_gc_toggleref_add",
    "mono_gc_toggleref_register_callback",
    "mono_gc_walk_heap",
    "mono_gc_wbarrier_arrayref_copy",
    "mono_gc_wbarrier_generic_nostore",
    "mono_gc_wbarrier_generic_store",
    "mono_gc_wbarrier_generic_store_atomic",
    "mono_gc_wbarrier_object_copy",
    "mono_gc_wbarrier_set_arrayref",
    "mono_gc_wbarrier_set_field",
    "mono_gc_wbarrier_value_copy",
    "mono_gchandle_free",
    "mono_gchandle_free_v2",
    "mono_gchandle_get_target",
    "mono_gchandle_get_target_v2",
    "mono_gchandle_is_in_domain",
    "mono_gchandle_is_in_domain_v2",
    "mono_gchandle_new",
    "mono_gchandle_new_v2",
    "mono_gchandle_new_weakref",
    "mono_gchandle_new_weakref_v2",
    "mono_get_array_class",
    "mono_get_boolean_class",
    "mono_get_byte_class",
    "mono_get_char_class",
    "mono_get_config_dir",
    "mono_get_corlib",
    "mono_get_dbnull_object",
    "mono_get_delegate_begin_invoke",
    "mono_get_delegate_end_invoke",
    "mono_get_delegate_invoke",
    "mono_get_double_class",
    "mono_get_enum_class",
    "mono_get_exception_appdomain_unloaded",
    "mono_get_exception_argument",
    "mono_get_exception_argument_null",
    "mono_get_exception_argument_out_of_range",
    "mono_get_exception_arithmetic",
    "mono_get_exception_array_type_mismatch",
    "mono_get_exception_bad_image_format",
    "mono_get_exception_bad_image_format2",
    "mono_get_exception_cannot_unload_appdomain",
    "mono_get_exception_class",
    "mono_get_exception_divide_by_zero",
    "mono_get_exception_execution_engine",
    "mono_get_exception_field_access",
    "mono_get_exception_file_not_found",
    "mono_get_exception_file_not_found2",
    "mono_get_exception_index_out_of_range",
    "mono_get_exception_invalid_cast",
    "mono_get_exception_invalid_operation",
    "mono_get_exception_io",
    "mono_get_exception_method_access",
    "mono_get_exception_missing_field",
    "mono_get_exception_missing_method",
    "mono_get_exception_not_implemented",
    "mono_get_exception_not_supported",
    "mono_get_exception_null_reference",
    "mono_get_exception_out_of_memory",
    "mono_get_exception_overflow",
    "mono_get_exception_reflection_type_load",
    "mono_get_exception_runtime_wrapped",
    "mono_get_exception_security",
    "mono_get_exception_serialization",
    "mono_get_exception_stack_overflow",
    "mono_get_exception_synchronization_lock",
    "mono_get_exception_thread_abort",
    "mono_get_exception_thread_interrupted",
    "mono_get_exception_thread_state",
    "mono_get_exception_type_initialization",
    "mono_get_exception_type_load",
    "mono_get_inflated_method",
    "mono_get_int16_class",
    "mono_get_int32_class",
    "mono_get_int64_class",
    "mono_get_intptr_class",
    "mono_get_machine_config",
    "mono_get_method",
    "mono_get_method_constrained",
    "mono_get_method_full",
    "mono_get_object_class",
    "mono_get_root_domain",
    "mono_get_runtime_build_info",
    "mono_get_sbyte_class",
    "mono_get_single_class",
    "mono_get_string_class",
    "mono_get_thread_class",
    "mono_get_uint16_class",
    "mono_get_uint32_class",
    "mono_get_uint64_class",
    "mono_get_uintptr_class",
    "mono_get_void_class",
    "mono_guid_to_string",
    "mono_guid_to_string_minimal",
    "mono_hazard_pointer_get",
    "mono_icall_table_init",
    "mono_image_add_to_name_cache",
    "mono_image_addref",
    "mono_image_close",
    "mono_image_ensure_section",
    "mono_image_ensure_section_idx",
    "mono_image_fixup_vtable",
    "mono_image_get_assembly",
    "mono_image_get_entry_point",
    "mono_image_get_filename",
    "mono_image_get_guid",
    "mono_image_get_name",
    "mono_image_get_public_key",
    "mono_image_get_resource",
    "mono_image_get_strong_name",
    "mono_image_get_table_info",
    "mono_image_get_table_rows",
    "mono_image_has_authenticode_entry",
    "mono_image_init",
    "mono_image_init_name_cache",
    "mono_image_is_dynamic",
    "mono_image_load_file_for_image",
    "mono_image_load_module",
    "mono_image_loaded",
    "mono_image_loaded_by_guid",
    "mono_image_loaded_by_guid_full",
    "mono_image_loaded_full",
    "mono_image_lookup_resource",
    "mono_image_open",
    "mono_image_open_from_data",
    "mono_image_open_from_data_alc",
    "mono_image_open_from_data_full",
    "mono_image_open_from_data_with_name",
    "mono_image_open_full",
    "mono_image_rva_map",
    "mono_image_strerror",
    "mono_image_strong_name_position",
    "mono_images_cleanup",
    "mono_images_init",
    "mono_init",
    "mono_init_from_assembly",
    "mono_init_version",
    "mono_install_assembly_load_hook",
    "mono_install_assembly_postload_refonly_search_hook",
    "mono_install_assembly_postload_search_hook",
    "mono_install_assembly_preload_hook",
    "mono_install_assembly_preload_hook_v3",
    "mono_install_assembly_refonly_preload_hook",
    "mono_install_assembly_refonly_search_hook",
    "mono_install_assembly_search_hook",
    "mono_install_ftnptr_eh_callback",
    "mono_install_load_aot_data_hook",
    "mono_install_runtime_cleanup",
    "mono_install_unhandled_exception_hook",
    "mono_is_debugger_attached",
    "mono_jit_aot_compiling",
    "mono_jit_cleanup",
    "mono_jit_exec",
    "mono_jit_info_get_code_size",
    "mono_jit_info_get_code_start",
    "mono_jit_info_get_method",
    "mono_jit_info_table_find",
    "mono_jit_init",
    "mono_jit_init_version",
    "mono_jit_init_version_for_test_only",
    "mono_jit_parse_options",
    "mono_jit_set_aot_mode",
    "mono_jit_set_aot_only",
    "mono_jit_set_domain",
    "mono_jit_set_trace_options",
    "mono_jit_thread_attach",
    "mono_ldstr",
    "mono_ldtoken",
    "mono_lls_find",
    "mono_lls_get_hazardous_pointer_with_mask",
    "mono_lls_init",
    "mono_lls_insert",
    "mono_lls_remove",
    "mono_load_remote_field",
    "mono_load_remote_field_new",
    "mono_loader_save_bundled_library",
    "mono_lock_free_alloc",
    "mono_lock_free_allocator_check_consistency",
    "mono_lock_free_allocator_init_allocator",
    "mono_lock_free_allocator_init_size_class",
    "mono_lock_free_free",
    "mono_lock_free_queue_dequeue",
    "mono_lock_free_queue_enqueue",
    "mono_lock_free_queue_init",
    "mono_lock_free_queue_node_init",
    "mono_lock_free_queue_node_unpoison",
    "mono_locks_dump",
    "mono_lookup_icall_symbol",
    "mono_lookup_internal_call",
    "mono_lookup_pinvoke_call",
    "mono_main",
    "mono_marshal_ilgen_init",
    "mono_marshal_set_last_error",
    "mono_marshal_string_to_utf16",
    "mono_md5_final",
    "mono_md5_get_digest",
    "mono_md5_get_digest_from_file",
    "mono_md5_init",
    "mono_md5_update",
    "mono_mem_account_register_counters",
    "mono_mem_account_type_name",
    "mono_mempool_alloc",
    "mono_mempool_alloc0",
    "mono_mempool_contains_addr",
    "mono_mempool_destroy",
    "mono_mempool_foreach_block",
    "mono_mempool_get_allocated",
    "mono_mempool_invalidate",
    "mono_mempool_new",
    "mono_mempool_new_size",
    "mono_mempool_stats",
    "mono_mempool_strdup",
    "mono_metadata_blob_heap",
    "mono_metadata_cleanup",
    "mono_metadata_compute_size",
    "mono_metadata_custom_attrs_from_index",
    "mono_metadata_declsec_from_index",
    "mono_metadata_decode_blob_size",
    "mono_metadata_decode_row",
    "mono_metadata_decode_row_col",
    "mono_metadata_decode_signed_value",
    "mono_metadata_decode_table_row",
    "mono_metadata_decode_table_row_col",
    "mono_metadata_decode_value",
    "mono_metadata_encode_value",
    "mono_metadata_events_from_typedef",
    "mono_metadata_field_info",
    "mono_metadata_field_info_with_mempool",
    "mono_metadata_free_array",
    "mono_metadata_free_inflated_signature",
    "mono_metadata_free_marshal_spec",
    "mono_metadata_free_method_signature",
    "mono_metadata_free_mh",
    "mono_metadata_free_type",
    "mono_metadata_generic_class_foreach",
    "mono_metadata_generic_class_is_valuetype",
    "mono_metadata_get_constant_index",
    "mono_metadata_get_generic_param_row",
    "mono_metadata_get_inflated_signature",
    "mono_metadata_get_marshal_info",
    "mono_metadata_guid_heap",
    "mono_metadata_implmap_from_method",
    "mono_metadata_init",
    "mono_metadata_interfaces_from_typedef",
    "mono_metadata_load_generic_param_constraints_checked",
    "mono_metadata_load_generic_params",
    "mono_metadata_locate",
    "mono_metadata_locate_token",
    "mono_metadata_methods_from_event",
    "mono_metadata_methods_from_property",
    "mono_metadata_nested_in_typedef",
    "mono_metadata_nesting_typedef",
    "mono_metadata_packing_from_typedef",
    "mono_metadata_parse_array",
    "mono_metadata_parse_custom_mod",
    "mono_metadata_parse_field_type",
    "mono_metadata_parse_marshal_spec",
    "mono_metadata_parse_method_signature",
    "mono_metadata_parse_method_signature_full",
    "mono_metadata_parse_mh",
    "mono_metadata_parse_mh_full",
    "mono_metadata_parse_param",
    "mono_metadata_parse_signature",
    "mono_metadata_parse_type",
    "mono_metadata_parse_typedef_or_ref",
    "mono_metadata_properties_from_typedef",
    "mono_metadata_signature_alloc",
    "mono_metadata_signature_dup",
    "mono_metadata_signature_equal",
    "mono_metadata_string_heap",
    "mono_metadata_token_from_dor",
    "mono_metadata_translate_token_index",
    "mono_metadata_type_equal",
    "mono_metadata_type_hash",
    "mono_metadata_typedef_from_field",
    "mono_metadata_typedef_from_method",
    "mono_metadata_user_string",
    "mono_method_body_get_object",
    "mono_method_builder_ilgen_init",
    "mono_method_can_access_field",
    "mono_method_can_access_method",
    "mono_method_desc_free",
    "mono_method_desc_from_method",
    "mono_method_desc_full_match",
    "mono_method_desc_is_full",
    "mono_method_desc_match",
    "mono_method_desc_new",
    "mono_method_desc_search_in_class",
    "mono_method_desc_search_in_image",
    "mono_method_full_name",
    "mono_method_get_class",
    "mono_method_get_context",
    "mono_method_get_flags",
    "mono_method_get_full_name",
    "mono_method_get_generic_container",
    "mono_method_get_header",
    "mono_method_get_header_checked",
    "mono_method_get_index",
    "mono_method_get_last_managed",
    "mono_method_get_marshal_info",
    "mono_method_get_name",
    "mono_method_get_object",
    "mono_method_get_param_names",
    "mono_method_get_param_token",
    "mono_method_get_reflection_name",
    "mono_method_get_signature",
    "mono_method_get_signature_full",
    "mono_method_get_token",
    "mono_method_get_unmanaged_thunk",
    "mono_method_has_marshal_info",
    "mono_method_header_get_clauses",
    "mono_method_header_get_code",
    "mono_method_header_get_locals",
    "mono_method_header_get_num_clauses",
    "mono_method_print_code",
    "mono_method_signature",
    "mono_method_signature_checked_slow",
    "mono_method_signature_internal_slow",
    "mono_method_verify",
    "mono_mlist_alloc",
    "mono_mlist_append",
    "mono_mlist_get_data",
    "mono_mlist_last",
    "mono_mlist_length",
    "mono_mlist_next",
    "mono_mlist_prepend",
    "mono_mlist_remove_item",
    "mono_mlist_set_data",
    "mono_mlist_set_next",
    "mono_module_file_get_object",
    "mono_module_get_object",
    "mono_monitor_enter",
    "mono_monitor_enter_v4",
    "mono_monitor_exit",
    "mono_monitor_try_enter",
    "mono_mprotect",
    "mono_native_getrootdir",
    "mono_native_thread_create",
    "mono_native_thread_id_equals",
    "mono_native_thread_id_get",
    "mono_native_thread_join",
    "mono_native_thread_set_name",
    "mono_object_castclass_mbyref",
    "mono_object_clone",
    "mono_object_describe",
    "mono_object_describe_fields",
    "mono_object_get_class",
    "mono_object_get_domain",
    "mono_object_get_size",
    "mono_object_get_size_internal",
    "mono_object_get_virtual_method",
    "mono_object_get_vtable",
    "mono_object_get_vtable_internal",
    "mono_object_hash",
    "mono_object_isinst",
    "mono_object_isinst_mbyref",
    "mono_object_new",
    "mono_object_new_alloc_specific",
    "mono_object_new_fast",
    "mono_object_new_from_token",
    "mono_object_new_specific",
    "mono_object_to_string",
    "mono_object_unbox",
    "mono_opcode_name",
    "mono_opcode_value",
    "mono_os_event_destroy",
    "mono_os_event_init",
    "mono_os_event_reset",
    "mono_os_event_set",
    "mono_os_event_wait_multiple",
    "mono_os_event_wait_one",
    "mono_pagesize",
    "mono_param_get_objects",
    "mono_parse_default_optimizations",
    "mono_parse_env_options",
    "mono_parse_options_from",
    "mono_path_canonicalize",
    "mono_path_resolve_symlinks",
    "mono_pe_file_open",
    "mono_perfcounter_foreach",
    "mono_perfcounters_init",
    "mono_personality",
    "mono_pmip",
    "mono_poll",
    "mono_ppdb_get_signature",
    "mono_print_method_from_ip",
    "mono_print_thread_dump",
    "mono_print_thread_dump_from_ctx",
    "mono_print_unhandled_exception",
    "mono_profiler_call_context_free_buffer",
    "mono_profiler_call_context_get_argument",
    "mono_profiler_call_context_get_local",
    "mono_profiler_call_context_get_result",
    "mono_profiler_call_context_get_this",
    "mono_profiler_create",
    "mono_profiler_enable_allocations",
    "mono_profiler_enable_call_context_introspection",
    "mono_profiler_enable_clauses",
    "mono_profiler_enable_coverage",
    "mono_profiler_enable_sampling",
    "mono_profiler_get_all_coverage_data",
    "mono_profiler_get_coverage_data",
    "mono_profiler_get_sample_mode",
    "mono_profiler_install",
    "mono_profiler_install_allocation",
    "mono_profiler_install_enter_leave",
    "mono_profiler_install_exception",
    "mono_profiler_install_gc",
    "mono_profiler_install_jit_end",
    "mono_profiler_install_thread",
    "mono_profiler_load",
    "mono_profiler_reset_all_coverage",
    "mono_profiler_reset_coverage",
    "mono_profiler_set_call_instrumentation_filter_callback",
    "mono_profiler_set_cleanup_callback",
    "mono_profiler_set_coverage_filter_callback",
    "mono_profiler_set_events",
    "mono_profiler_set_sample_mode",
    "mono_property_get_flags",
    "mono_property_get_get_method",
    "mono_property_get_name",
    "mono_property_get_object",
    "mono_property_get_parent",
    "mono_property_get_set_method",
    "mono_property_get_value",
    "mono_property_hash_destroy",
    "mono_property_hash_insert",
    "mono_property_hash_lookup",
    "mono_property_hash_new",
    "mono_property_hash_remove_object",
    "mono_property_set_value",
    "mono_ptr_class_get",
    "mono_raise_exception",
    "mono_reflection_assembly_get_assembly",
    "mono_reflection_free_type_info",
    "mono_reflection_get_custom_attrs",
    "mono_reflection_get_custom_attrs_blob",
    "mono_reflection_get_custom_attrs_by_type",
    "mono_reflection_get_custom_attrs_data",
    "mono_reflection_get_custom_attrs_info",
    "mono_reflection_get_token",
    "mono_reflection_get_type",
    "mono_reflection_parse_type",
    "mono_reflection_type_from_name",
    "mono_reflection_type_get_type",
    "mono_register_bundled_assemblies",
    "mono_register_bundled_satellite_assemblies",
    "mono_register_config_for_assembly",
    "mono_register_machine_config",
    "mono_register_symfile_for_assembly",
    "mono_regression_test_step",
    "mono_reraise_exception",
    "mono_runtime_class_init",
    "mono_runtime_cleanup",
    "mono_runtime_delegate_invoke",
    "mono_runtime_exec_main",
    "mono_runtime_exec_managed_code",
    "mono_runtime_get_aotid",
    "mono_runtime_get_main_args",
    "mono_runtime_init",
    "mono_runtime_invoke",
    "mono_runtime_invoke_array",
    "mono_runtime_is_shutting_down",
    "mono_runtime_object_init",
    "mono_runtime_quit",
    "mono_runtime_resource_check_limit",
    "mono_runtime_resource_limit",
    "mono_runtime_resource_set_callback",
    "mono_runtime_run_main",
    "mono_runtime_set_main_args",
    "mono_runtime_set_pending_exception",
    "mono_runtime_set_shutting_down",
    "mono_runtime_try_invoke",
    "mono_runtime_unhandled_exception_policy_set",
    "mono_security_core_clr_get_options",
    "mono_security_core_clr_require_elevated_permissions",
    "mono_security_core_clr_set_options",
    "mono_security_enable_core_clr",
    "mono_security_set_core_clr_platform_callback",
    "mono_security_set_mode",
    "mono_set_allocator_vtable",
    "mono_set_assemblies_path",
    "mono_set_assemblies_path_null_separated",
    "mono_set_break_policy",
    "mono_set_config_dir",
    "mono_set_crash_chaining",
    "mono_set_defaults",
    "mono_set_dirs",
    "mono_set_find_plugin_callback",
    "mono_set_ignore_version_and_key_when_finding_assemblies_already_loaded",
    "mono_set_is_debugger_attached",
    "mono_set_rootdir",
    "mono_set_signal_chaining",
    "mono_set_use_llvm",
    "mono_setmmapjit",
    "mono_sha1_final",
    "mono_sha1_get_digest",
    "mono_sha1_get_digest_from_file",
    "mono_sha1_init",
    "mono_sha1_update",
    "mono_shared_area",
    "mono_shared_area_for_pid",
    "mono_shared_area_instances",
    "mono_shared_area_remove",
    "mono_shared_area_unload",
    "mono_signature_explicit_this",
    "mono_signature_full_name",
    "mono_signature_get_call_conv",
    "mono_signature_get_desc",
    "mono_signature_get_param_count",
    "mono_signature_get_params",
    "mono_signature_get_return_type",
    "mono_signature_hash",
    "mono_signature_is_instance",
    "mono_signature_param_is_out",
    "mono_signature_vararg_start",
    "mono_stack_walk",
    "mono_stack_walk_async_safe",
    "mono_stack_walk_no_il",
    "mono_store_remote_field",
    "mono_store_remote_field_new",
    "mono_string_chars",
    "mono_string_empty",
    "mono_string_empty_wrapper",
    "mono_string_equal",
    "mono_string_from_bstr",
    "mono_string_from_utf16",
    "mono_string_from_utf32",
    "mono_string_hash",
    "mono_string_intern",
    "mono_string_is_interned",
    "mono_string_length",
    "mono_string_new",
    "mono_string_new_checked",
    "mono_string_new_len",
    "mono_string_new_size",
    "mono_string_new_utf16",
    "mono_string_new_utf32",
    "mono_string_new_wrapper",
    "mono_string_to_utf16",
    "mono_string_to_utf32",
    "mono_string_to_utf8",
    "mono_string_to_utf8_checked",
    "mono_stringify_assembly_name",
    "mono_table_info_get_rows",
    "mono_thread_attach",
    "mono_thread_cleanup",
    "mono_thread_create",
    "mono_thread_current",
    "mono_thread_detach",
    "mono_thread_detach_if_exiting",
    "mono_thread_exit",
    "mono_thread_get_coop_aware",
    "mono_thread_get_main",
    "mono_thread_get_managed_id",
    "mono_thread_get_name_utf8",
    "mono_thread_get_undeniable_exception",
    "mono_thread_has_sufficient_execution_stack",
    "mono_thread_hazardous_queue_free",
    "mono_thread_hazardous_try_free",
    "mono_thread_hazardous_try_free_all",
    "mono_thread_info_attach",
    "mono_thread_info_current_unchecked",
    "mono_thread_info_detach",
    "mono_thread_info_get_flags",
    "mono_thread_info_get_small_id",
    "mono_thread_info_get_tools_data",
    "mono_thread_info_install_interrupt",
    "mono_thread_info_register_small_id",
    "mono_thread_info_set_flags",
    "mono_thread_info_set_tools_data",
    "mono_thread_info_uninstall_interrupt",
    "mono_thread_info_yield",
    "mono_thread_init",
    "mono_thread_internal_attach",
    "mono_thread_internal_current",
    "mono_thread_internal_detach",
    "mono_thread_is_foreign",
    "mono_thread_manage",
    "mono_thread_new_init",
    "mono_thread_pool_cleanup",
    "mono_thread_pop_appdomain_ref",
    "mono_thread_push_appdomain_ref",
    "mono_thread_set_coop_aware",
    "mono_thread_set_main",
    "mono_thread_set_manage_callback",
    "mono_thread_set_name",
    "mono_thread_stop",
    "mono_thread_suspend_all_other_threads",
    "mono_threads_assert_gc_safe_region",
    "mono_threads_assert_gc_unsafe_region",
    "mono_threads_attach_coop",
    "mono_threads_attach_tools_thread",
    "mono_threads_detach_coop",
    "mono_threads_enter_gc_safe_region",
    "mono_threads_enter_gc_safe_region_internal",
    "mono_threads_enter_gc_safe_region_unbalanced",
    "mono_threads_enter_gc_safe_region_with_info",
    "mono_threads_enter_gc_unsafe_region",
    "mono_threads_enter_gc_unsafe_region_unbalanced",
    "mono_threads_enter_gc_unsafe_region_with_info",
    "mono_threads_exit_gc_safe_region",
    "mono_threads_exit_gc_safe_region_internal",
    "mono_threads_exit_gc_safe_region_unbalanced",
    "mono_threads_exit_gc_unsafe_region",
    "mono_threads_exit_gc_unsafe_region_internal",
    "mono_threads_exit_gc_unsafe_region_unbalanced",
    "mono_threads_get_default_stacksize",
    "mono_threads_request_thread_dump",
    "mono_threads_set_default_stacksize",
    "mono_threads_set_shutting_down",
    "mono_trace_init",
    "mono_trace_set_level_string",
    "mono_trace_set_log_handler",
    "mono_trace_set_mask_string",
    "mono_trace_set_print_handler",
    "mono_trace_set_printerr_handler",
    "mono_tracev_inner",
    "mono_type_create_from_typespec",
    "mono_type_full_name",
    "mono_type_generic_inst_is_valuetype",
    "mono_type_get_array_type",
    "mono_type_get_attrs",
    "mono_type_get_class",
    "mono_type_get_desc",
    "mono_type_get_modifiers",
    "mono_type_get_name",
    "mono_type_get_name_full",
    "mono_type_get_object",
    "mono_type_get_ptr_type",
    "mono_type_get_signature",
    "mono_type_get_type",
    "mono_type_get_underlying_type",
    "mono_type_is_byref",
    "mono_type_is_generic_parameter",
    "mono_type_is_pointer",
    "mono_type_is_primitive",
    "mono_type_is_reference",
    "mono_type_is_struct",
    "mono_type_is_valid_enum_basetype",
    "mono_type_is_void",
    "mono_type_size",
    "mono_type_stack_size",
    "mono_type_to_unmanaged",
    "mono_unhandled_exception",
    "mono_unicode_from_external",
    "mono_unicode_to_external",
    "mono_unity_alloc",
    "mono_unity_allocation_granularity",
    "mono_unity_array_new_2d",
    "mono_unity_array_new_3d",
    "mono_unity_array_object_header_size",
    "mono_unity_assembly_mempool_chunk_foreach",
    "mono_unity_backtrace_from_context",
    "mono_unity_capture_memory_snapshot",
    "mono_unity_class_field_is_literal",
    "mono_unity_class_for_each",
    "mono_unity_class_get",
    "mono_unity_class_get_checked",
    "mono_unity_class_get_data_size",
    "mono_unity_class_get_generic_argument_at",
    "mono_unity_class_get_generic_argument_count",
    "mono_unity_class_get_generic_parameter_at",
    "mono_unity_class_get_generic_parameter_count",
    "mono_unity_class_get_generic_type_definition",
    "mono_unity_class_has_failure",
    "mono_unity_class_is_abstract",
    "mono_unity_class_is_inited",
    "mono_unity_class_is_interface",
    "mono_unity_class_is_open_constructed_type",
    "mono_unity_class_try_get_vtable",
    "mono_unity_custom_attrs_construct",
    "mono_unity_domain_mempool_chunk_foreach",
    "mono_unity_domain_set_config",
    "mono_unity_domain_unload",
    "mono_unity_error_convert_to_exception",
    "mono_unity_field_from_token_checked",
    "mono_unity_free_captured_memory_snapshot",
    "mono_unity_g_free",
    "mono_unity_gc_disable",
    "mono_unity_gc_enable",
    "mono_unity_gc_handles_foreach_get_target",
    "mono_unity_gc_heap_foreach",
    "mono_unity_gc_is_disabled",
    "mono_unity_gc_set_mode",
    "mono_unity_get_data_dir",
    "mono_unity_get_method_checked",
    "mono_unity_get_unitytls_interface",
    "mono_unity_heap_validation_from_statics",
    "mono_unity_image_set_mempool_chunk_foreach",
    "mono_unity_install_memory_callbacks",
    "mono_unity_install_unitytls_interface",
    "mono_unity_jit_cleanup",
    "mono_unity_liveness_allocate_struct",
    "mono_unity_liveness_calculation_from_root",
    "mono_unity_liveness_calculation_from_statics",
    "mono_unity_liveness_finalize",
    "mono_unity_liveness_free_struct",
    "mono_unity_loader_get_last_error_and_error_prepare_exception",
    "mono_unity_managed_callstack",
    "mono_unity_method_get_token",
    "mono_unity_object_header_size",
    "mono_unity_offset_of_array_bounds_in_array_object_header",
    "mono_unity_offset_of_array_length_in_array_object_header",
    "mono_unity_register_path_remapper",
    "mono_unity_root_domain_mempool_chunk_foreach",
    "mono_unity_runtime_set_main_args",
    "mono_unity_set_data_dir",
    "mono_unity_set_editor_logging_callback",
    "mono_unity_set_embeddinghostname",
    "mono_unity_set_enable_handler_block_guards",
    "mono_unity_set_vprintf_func",
    "mono_unity_socket_security_enabled_set",
    "mono_unity_start_gc_world",
    "mono_unity_stop_gc_world",
    "mono_unity_string_empty_wrapper",
    "mono_unity_thread_fast_attach",
    "mono_unity_thread_fast_detach",
    "mono_unity_type_get_name_full_chunked",
    "mono_unity_type_is_pointer_type",
    "mono_unity_type_is_static",
    "mono_unity_vtable_get_static_field_data",
    "mono_upgrade_remote_class_wrapper",
    "mono_utf8_from_external",
    "mono_utf8_validate_and_len",
    "mono_utf8_validate_and_len_with_bounds",
    "mono_validate_object_pointer",
    "mono_validate_string_pointer",
    "mono_valloc",
    "mono_valloc_aligned",
    "mono_valloc_granule",
    "mono_value_box",
    "mono_value_copy",
    "mono_value_copy_array",
    "mono_value_describe_fields",
    "mono_verifier_set_mode",
    "mono_verify_corlib",
    "mono_vfree",
    "mono_vtable_class",
    "mono_vtable_class_internal",
    "mono_vtable_domain",
    "mono_vtable_domain_internal",
    "mono_vtable_get_static_field_data",
    "mono_win32_compat_CopyMemory",
    "mono_win32_compat_FillMemory",
    "mono_win32_compat_MoveMemory",
    "mono_win32_compat_ZeroMemory",
    "unity_mono_method_is_generic",
    "unity_mono_method_is_inflated",
    "unity_mono_reflection_method_get_method",
    "mono_gc_set_heap_validate_frequency",
    "mono_gc_set_heap_verifier_callback",
    "mono_unity_lock_dynamic_function_access_tables64",
    "mono_unity_unlock_dynamic_function_access_tables64",
};
const y0_export y0_mono_exports[] = {
    { "mono-2.0-bdwgc", "mono_add_internal_call", m_mono_add_internal_call },
    { "mono-2.0-bdwgc", "mono_add_internal_call_internal", m_mono_add_internal_call_internal },
    { "mono-2.0-bdwgc", "mono_add_internal_call_with_flags", m_mono_add_internal_call_with_flags },
    { "mono-2.0-bdwgc", "mono_aot_register_module", m_mono_aot_register_module },
    { "mono-2.0-bdwgc", "mono_array_addr_with_size", m_mono_array_addr_with_size },
    { "mono-2.0-bdwgc", "mono_array_class_get", m_mono_array_class_get },
    { "mono-2.0-bdwgc", "mono_array_clone", m_mono_array_clone },
    { "mono-2.0-bdwgc", "mono_array_element_size", m_mono_array_element_size },
    { "mono-2.0-bdwgc", "mono_array_length", m_mono_array_length },
    { "mono-2.0-bdwgc", "mono_array_new", m_mono_array_new },
    { "mono-2.0-bdwgc", "mono_array_new_full", m_mono_array_new_full },
    { "mono-2.0-bdwgc", "mono_array_new_specific", m_mono_array_new_specific },
    { "mono-2.0-bdwgc", "mono_assemblies_cleanup", m_mono_assemblies_cleanup },
    { "mono-2.0-bdwgc", "mono_assemblies_init", m_mono_assemblies_init },
    { "mono-2.0-bdwgc", "mono_assembly_addref", m_mono_assembly_addref },
    { "mono-2.0-bdwgc", "mono_assembly_close", m_mono_assembly_close },
    { "mono-2.0-bdwgc", "mono_assembly_fill_assembly_name", m_mono_assembly_fill_assembly_name },
    { "mono-2.0-bdwgc", "mono_assembly_foreach", m_mono_assembly_foreach },
    { "mono-2.0-bdwgc", "mono_assembly_get_assemblyref", m_mono_assembly_get_assemblyref },
    { "mono-2.0-bdwgc", "mono_assembly_get_image", m_mono_assembly_get_image },
    { "mono-2.0-bdwgc", "mono_assembly_get_image_internal", m_mono_assembly_get_image_internal },
    { "mono-2.0-bdwgc", "mono_assembly_get_main", m_mono_assembly_get_main },
    { "mono-2.0-bdwgc", "mono_assembly_get_name", m_mono_assembly_get_name },
    { "mono-2.0-bdwgc", "mono_assembly_get_name_internal", m_mono_assembly_get_name_internal },
    { "mono-2.0-bdwgc", "mono_assembly_get_object", m_mono_assembly_get_object },
    { "mono-2.0-bdwgc", "mono_assembly_getrootdir", m_mono_assembly_getrootdir },
    { "mono-2.0-bdwgc", "mono_assembly_invoke_load_hook", m_mono_assembly_invoke_load_hook },
    { "mono-2.0-bdwgc", "mono_assembly_invoke_search_hook", m_mono_assembly_invoke_search_hook },
    { "mono-2.0-bdwgc", "mono_assembly_load", m_mono_assembly_load },
    { "mono-2.0-bdwgc", "mono_assembly_load_from", m_mono_assembly_load_from },
    { "mono-2.0-bdwgc", "mono_assembly_load_from_full", m_mono_assembly_load_from_full },
    { "mono-2.0-bdwgc", "mono_assembly_load_full", m_mono_assembly_load_full },
    { "mono-2.0-bdwgc", "mono_assembly_load_full_alc", m_mono_assembly_load_full_alc },
    { "mono-2.0-bdwgc", "mono_assembly_load_module", m_mono_assembly_load_module },
    { "mono-2.0-bdwgc", "mono_assembly_load_module_checked", m_mono_assembly_load_module_checked },
    { "mono-2.0-bdwgc", "mono_assembly_load_reference", m_mono_assembly_load_reference },
    { "mono-2.0-bdwgc", "mono_assembly_load_references", m_mono_assembly_load_references },
    { "mono-2.0-bdwgc", "mono_assembly_load_with_partial_name", m_mono_assembly_load_with_partial_name },
    { "mono-2.0-bdwgc", "mono_assembly_loaded", m_mono_assembly_loaded },
    { "mono-2.0-bdwgc", "mono_assembly_loaded_full", m_mono_assembly_loaded_full },
    { "mono-2.0-bdwgc", "mono_assembly_name_free", m_mono_assembly_name_free },
    { "mono-2.0-bdwgc", "mono_assembly_name_get_culture", m_mono_assembly_name_get_culture },
    { "mono-2.0-bdwgc", "mono_assembly_name_get_name", m_mono_assembly_name_get_name },
    { "mono-2.0-bdwgc", "mono_assembly_name_get_pubkeytoken", m_mono_assembly_name_get_pubkeytoken },
    { "mono-2.0-bdwgc", "mono_assembly_name_get_version", m_mono_assembly_name_get_version },
    { "mono-2.0-bdwgc", "mono_assembly_name_new", m_mono_assembly_name_new },
    { "mono-2.0-bdwgc", "mono_assembly_name_parse", m_mono_assembly_name_parse },
    { "mono-2.0-bdwgc", "mono_assembly_names_equal", m_mono_assembly_names_equal },
    { "mono-2.0-bdwgc", "mono_assembly_open", m_mono_assembly_open },
    { "mono-2.0-bdwgc", "mono_assembly_open_full", m_mono_assembly_open_full },
    { "mono-2.0-bdwgc", "mono_assembly_set_main", m_mono_assembly_set_main },
    { "mono-2.0-bdwgc", "mono_assembly_setrootdir", m_mono_assembly_setrootdir },
    { "mono-2.0-bdwgc", "mono_bitset_alloc_size", m_mono_bitset_alloc_size },
    { "mono-2.0-bdwgc", "mono_bitset_clear", m_mono_bitset_clear },
    { "mono-2.0-bdwgc", "mono_bitset_clear_all", m_mono_bitset_clear_all },
    { "mono-2.0-bdwgc", "mono_bitset_clone", m_mono_bitset_clone },
    { "mono-2.0-bdwgc", "mono_bitset_copyto", m_mono_bitset_copyto },
    { "mono-2.0-bdwgc", "mono_bitset_count", m_mono_bitset_count },
    { "mono-2.0-bdwgc", "mono_bitset_equal", m_mono_bitset_equal },
    { "mono-2.0-bdwgc", "mono_bitset_find_first", m_mono_bitset_find_first },
    { "mono-2.0-bdwgc", "mono_bitset_find_first_unset", m_mono_bitset_find_first_unset },
    { "mono-2.0-bdwgc", "mono_bitset_find_last", m_mono_bitset_find_last },
    { "mono-2.0-bdwgc", "mono_bitset_find_start", m_mono_bitset_find_start },
    { "mono-2.0-bdwgc", "mono_bitset_foreach", m_mono_bitset_foreach },
    { "mono-2.0-bdwgc", "mono_bitset_free", m_mono_bitset_free },
    { "mono-2.0-bdwgc", "mono_bitset_intersection", m_mono_bitset_intersection },
    { "mono-2.0-bdwgc", "mono_bitset_intersection_2", m_mono_bitset_intersection_2 },
    { "mono-2.0-bdwgc", "mono_bitset_invert", m_mono_bitset_invert },
    { "mono-2.0-bdwgc", "mono_bitset_mem_new", m_mono_bitset_mem_new },
    { "mono-2.0-bdwgc", "mono_bitset_new", m_mono_bitset_new },
    { "mono-2.0-bdwgc", "mono_bitset_set", m_mono_bitset_set },
    { "mono-2.0-bdwgc", "mono_bitset_set_all", m_mono_bitset_set_all },
    { "mono-2.0-bdwgc", "mono_bitset_size", m_mono_bitset_size },
    { "mono-2.0-bdwgc", "mono_bitset_sub", m_mono_bitset_sub },
    { "mono-2.0-bdwgc", "mono_bitset_test", m_mono_bitset_test },
    { "mono-2.0-bdwgc", "mono_bitset_test_bulk", m_mono_bitset_test_bulk },
    { "mono-2.0-bdwgc", "mono_bitset_union", m_mono_bitset_union },
    { "mono-2.0-bdwgc", "mono_bounded_array_class_get", m_mono_bounded_array_class_get },
    { "mono-2.0-bdwgc", "mono_callspec_cleanup", m_mono_callspec_cleanup },
    { "mono-2.0-bdwgc", "mono_callspec_eval", m_mono_callspec_eval },
    { "mono-2.0-bdwgc", "mono_callspec_eval_exception", m_mono_callspec_eval_exception },
    { "mono-2.0-bdwgc", "mono_callspec_parse", m_mono_callspec_parse },
    { "mono-2.0-bdwgc", "mono_check_corlib_version", m_mono_check_corlib_version },
    { "mono-2.0-bdwgc", "mono_class_array_element_size", m_mono_class_array_element_size },
    { "mono-2.0-bdwgc", "mono_class_data_size", m_mono_class_data_size },
    { "mono-2.0-bdwgc", "mono_class_describe_statics", m_mono_class_describe_statics },
    { "mono-2.0-bdwgc", "mono_class_enum_basetype", m_mono_class_enum_basetype },
    { "mono-2.0-bdwgc", "mono_class_from_generic_parameter", m_mono_class_from_generic_parameter },
    { "mono-2.0-bdwgc", "mono_class_from_mono_type", m_mono_class_from_mono_type },
    { "mono-2.0-bdwgc", "mono_class_from_mono_type_internal", m_mono_class_from_mono_type_internal },
    { "mono-2.0-bdwgc", "mono_class_from_name", m_mono_class_from_name },
    { "mono-2.0-bdwgc", "mono_class_from_name_case", m_mono_class_from_name_case },
    { "mono-2.0-bdwgc", "mono_class_from_typeref", m_mono_class_from_typeref },
    { "mono-2.0-bdwgc", "mono_class_from_typeref_checked", m_mono_class_from_typeref_checked },
    { "mono-2.0-bdwgc", "mono_class_get", m_mono_class_get },
    { "mono-2.0-bdwgc", "mono_class_get_byref_type", m_mono_class_get_byref_type },
    { "mono-2.0-bdwgc", "mono_class_get_checked", m_mono_class_get_checked },
    { "mono-2.0-bdwgc", "mono_class_get_context", m_mono_class_get_context },
    { "mono-2.0-bdwgc", "mono_class_get_element_class", m_mono_class_get_element_class },
    { "mono-2.0-bdwgc", "mono_class_get_event_token", m_mono_class_get_event_token },
    { "mono-2.0-bdwgc", "mono_class_get_events", m_mono_class_get_events },
    { "mono-2.0-bdwgc", "mono_class_get_field", m_mono_class_get_field },
    { "mono-2.0-bdwgc", "mono_class_get_field_from_name", m_mono_class_get_field_from_name },
    { "mono-2.0-bdwgc", "mono_class_get_field_token", m_mono_class_get_field_token },
    { "mono-2.0-bdwgc", "mono_class_get_fields", m_mono_class_get_fields },
    { "mono-2.0-bdwgc", "mono_class_get_flags", m_mono_class_get_flags },
    { "mono-2.0-bdwgc", "mono_class_get_full", m_mono_class_get_full },
    { "mono-2.0-bdwgc", "mono_class_get_image", m_mono_class_get_image },
    { "mono-2.0-bdwgc", "mono_class_get_interfaces", m_mono_class_get_interfaces },
    { "mono-2.0-bdwgc", "mono_class_get_method_from_name", m_mono_class_get_method_from_name },
    { "mono-2.0-bdwgc", "mono_class_get_method_from_name_flags", m_mono_class_get_method_from_name_flags },
    { "mono-2.0-bdwgc", "mono_class_get_methods", m_mono_class_get_methods },
    { "mono-2.0-bdwgc", "mono_class_get_name", m_mono_class_get_name },
    { "mono-2.0-bdwgc", "mono_class_get_namespace", m_mono_class_get_namespace },
    { "mono-2.0-bdwgc", "mono_class_get_nested_types", m_mono_class_get_nested_types },
    { "mono-2.0-bdwgc", "mono_class_get_nesting_type", m_mono_class_get_nesting_type },
    { "mono-2.0-bdwgc", "mono_class_get_nullable_param", m_mono_class_get_nullable_param },
    { "mono-2.0-bdwgc", "mono_class_get_parent", m_mono_class_get_parent },
    { "mono-2.0-bdwgc", "mono_class_get_properties", m_mono_class_get_properties },
    { "mono-2.0-bdwgc", "mono_class_get_property_from_name", m_mono_class_get_property_from_name },
    { "mono-2.0-bdwgc", "mono_class_get_property_token", m_mono_class_get_property_token },
    { "mono-2.0-bdwgc", "mono_class_get_rank", m_mono_class_get_rank },
    { "mono-2.0-bdwgc", "mono_class_get_type", m_mono_class_get_type },
    { "mono-2.0-bdwgc", "mono_class_get_type_token", m_mono_class_get_type_token },
    { "mono-2.0-bdwgc", "mono_class_get_userdata", m_mono_class_get_userdata },
    { "mono-2.0-bdwgc", "mono_class_get_userdata_offset", m_mono_class_get_userdata_offset },
    { "mono-2.0-bdwgc", "mono_class_implements_interface", m_mono_class_implements_interface },
    { "mono-2.0-bdwgc", "mono_class_inflate_generic_method", m_mono_class_inflate_generic_method },
    { "mono-2.0-bdwgc", "mono_class_inflate_generic_type", m_mono_class_inflate_generic_type },
    { "mono-2.0-bdwgc", "mono_class_init", m_mono_class_init },
    { "mono-2.0-bdwgc", "mono_class_instance_size", m_mono_class_instance_size },
    { "mono-2.0-bdwgc", "mono_class_interface_offset", m_mono_class_interface_offset },
    { "mono-2.0-bdwgc", "mono_class_is_assignable_from", m_mono_class_is_assignable_from },
    { "mono-2.0-bdwgc", "mono_class_is_blittable", m_mono_class_is_blittable },
    { "mono-2.0-bdwgc", "mono_class_is_delegate", m_mono_class_is_delegate },
    { "mono-2.0-bdwgc", "mono_class_is_enum", m_mono_class_is_enum },
    { "mono-2.0-bdwgc", "mono_class_is_generic", m_mono_class_is_generic },
    { "mono-2.0-bdwgc", "mono_class_is_inflated", m_mono_class_is_inflated },
    { "mono-2.0-bdwgc", "mono_class_is_nullable", m_mono_class_is_nullable },
    { "mono-2.0-bdwgc", "mono_class_is_subclass_of", m_mono_class_is_subclass_of },
    { "mono-2.0-bdwgc", "mono_class_is_valid_enum", m_mono_class_is_valid_enum },
    { "mono-2.0-bdwgc", "mono_class_is_valuetype", m_mono_class_is_valuetype },
    { "mono-2.0-bdwgc", "mono_class_min_align", m_mono_class_min_align },
    { "mono-2.0-bdwgc", "mono_class_name_from_token", m_mono_class_name_from_token },
    { "mono-2.0-bdwgc", "mono_class_num_events", m_mono_class_num_events },
    { "mono-2.0-bdwgc", "mono_class_num_fields", m_mono_class_num_fields },
    { "mono-2.0-bdwgc", "mono_class_num_methods", m_mono_class_num_methods },
    { "mono-2.0-bdwgc", "mono_class_num_properties", m_mono_class_num_properties },
    { "mono-2.0-bdwgc", "mono_class_set_userdata", m_mono_class_set_userdata },
    { "mono-2.0-bdwgc", "mono_class_value_size", m_mono_class_value_size },
    { "mono-2.0-bdwgc", "mono_class_vtable", m_mono_class_vtable },
    { "mono-2.0-bdwgc", "mono_cli_rva_image_map", m_mono_cli_rva_image_map },
    { "mono-2.0-bdwgc", "mono_compile_method", m_mono_compile_method },
    { "mono-2.0-bdwgc", "mono_conc_hashtable_destroy", m_mono_conc_hashtable_destroy },
    { "mono-2.0-bdwgc", "mono_conc_hashtable_foreach", m_mono_conc_hashtable_foreach },
    { "mono-2.0-bdwgc", "mono_conc_hashtable_foreach_steal", m_mono_conc_hashtable_foreach_steal },
    { "mono-2.0-bdwgc", "mono_conc_hashtable_insert", m_mono_conc_hashtable_insert },
    { "mono-2.0-bdwgc", "mono_conc_hashtable_lookup", m_mono_conc_hashtable_lookup },
    { "mono-2.0-bdwgc", "mono_conc_hashtable_new", m_mono_conc_hashtable_new },
    { "mono-2.0-bdwgc", "mono_conc_hashtable_new_full", m_mono_conc_hashtable_new_full },
    { "mono-2.0-bdwgc", "mono_conc_hashtable_remove", m_mono_conc_hashtable_remove },
    { "mono-2.0-bdwgc", "mono_config_cleanup", m_mono_config_cleanup },
    { "mono-2.0-bdwgc", "mono_config_for_assembly", m_mono_config_for_assembly },
    { "mono-2.0-bdwgc", "mono_config_get_cpu", m_mono_config_get_cpu },
    { "mono-2.0-bdwgc", "mono_config_get_os", m_mono_config_get_os },
    { "mono-2.0-bdwgc", "mono_config_get_wordsize", m_mono_config_get_wordsize },
    { "mono-2.0-bdwgc", "mono_config_is_server_mode", m_mono_config_is_server_mode },
    { "mono-2.0-bdwgc", "mono_config_parse", m_mono_config_parse },
    { "mono-2.0-bdwgc", "mono_config_parse_memory", m_mono_config_parse_memory },
    { "mono-2.0-bdwgc", "mono_config_set_server_mode", m_mono_config_set_server_mode },
    { "mono-2.0-bdwgc", "mono_config_string_for_assembly_file", m_mono_config_string_for_assembly_file },
    { "mono-2.0-bdwgc", "mono_context_get", m_mono_context_get },
    { "mono-2.0-bdwgc", "mono_context_get_desc", m_mono_context_get_desc },
    { "mono-2.0-bdwgc", "mono_context_get_domain_id", m_mono_context_get_domain_id },
    { "mono-2.0-bdwgc", "mono_context_get_id", m_mono_context_get_id },
    { "mono-2.0-bdwgc", "mono_context_init", m_mono_context_init },
    { "mono-2.0-bdwgc", "mono_context_set", m_mono_context_set },
    { "mono-2.0-bdwgc", "mono_counter_get_name", m_mono_counter_get_name },
    { "mono-2.0-bdwgc", "mono_counter_get_section", m_mono_counter_get_section },
    { "mono-2.0-bdwgc", "mono_counter_get_size", m_mono_counter_get_size },
    { "mono-2.0-bdwgc", "mono_counter_get_type", m_mono_counter_get_type },
    { "mono-2.0-bdwgc", "mono_counter_get_unit", m_mono_counter_get_unit },
    { "mono-2.0-bdwgc", "mono_counter_get_variance", m_mono_counter_get_variance },
    { "mono-2.0-bdwgc", "mono_counters_cleanup", m_mono_counters_cleanup },
    { "mono-2.0-bdwgc", "mono_counters_dump", m_mono_counters_dump },
    { "mono-2.0-bdwgc", "mono_counters_enable", m_mono_counters_enable },
    { "mono-2.0-bdwgc", "mono_counters_foreach", m_mono_counters_foreach },
    { "mono-2.0-bdwgc", "mono_counters_init", m_mono_counters_init },
    { "mono-2.0-bdwgc", "mono_counters_on_register", m_mono_counters_on_register },
    { "mono-2.0-bdwgc", "mono_counters_register", m_mono_counters_register },
    { "mono-2.0-bdwgc", "mono_counters_register_with_size", m_mono_counters_register_with_size },
    { "mono-2.0-bdwgc", "mono_counters_sample", m_mono_counters_sample },
    { "mono-2.0-bdwgc", "mono_cpu_count", m_mono_cpu_count },
    { "mono-2.0-bdwgc", "mono_create_new_bundled_satellite_assembly", m_mono_create_new_bundled_satellite_assembly },
    { "mono-2.0-bdwgc", "mono_custom_attrs_construct", m_mono_custom_attrs_construct },
    { "mono-2.0-bdwgc", "mono_custom_attrs_free", m_mono_custom_attrs_free },
    { "mono-2.0-bdwgc", "mono_custom_attrs_from_assembly", m_mono_custom_attrs_from_assembly },
    { "mono-2.0-bdwgc", "mono_custom_attrs_from_class", m_mono_custom_attrs_from_class },
    { "mono-2.0-bdwgc", "mono_custom_attrs_from_event", m_mono_custom_attrs_from_event },
    { "mono-2.0-bdwgc", "mono_custom_attrs_from_field", m_mono_custom_attrs_from_field },
    { "mono-2.0-bdwgc", "mono_custom_attrs_from_index", m_mono_custom_attrs_from_index },
    { "mono-2.0-bdwgc", "mono_custom_attrs_from_method", m_mono_custom_attrs_from_method },
    { "mono-2.0-bdwgc", "mono_custom_attrs_from_param", m_mono_custom_attrs_from_param },
    { "mono-2.0-bdwgc", "mono_custom_attrs_from_property", m_mono_custom_attrs_from_property },
    { "mono-2.0-bdwgc", "mono_custom_attrs_get_attr", m_mono_custom_attrs_get_attr },
    { "mono-2.0-bdwgc", "mono_custom_attrs_get_attrs", m_mono_custom_attrs_get_attrs },
    { "mono-2.0-bdwgc", "mono_custom_attrs_has_attr", m_mono_custom_attrs_has_attr },
    { "mono-2.0-bdwgc", "mono_dangerous_add_raw_internal_call", m_mono_dangerous_add_raw_internal_call },
    { "mono-2.0-bdwgc", "mono_debug_add_delegate_trampoline", m_mono_debug_add_delegate_trampoline },
    { "mono-2.0-bdwgc", "mono_debug_add_method", m_mono_debug_add_method },
    { "mono-2.0-bdwgc", "mono_debug_cleanup", m_mono_debug_cleanup },
    { "mono-2.0-bdwgc", "mono_debug_close_image", m_mono_debug_close_image },
    { "mono-2.0-bdwgc", "mono_debug_close_mono_symbol_file", m_mono_debug_close_mono_symbol_file },
    { "mono-2.0-bdwgc", "mono_debug_domain_create", m_mono_debug_domain_create },
    { "mono-2.0-bdwgc", "mono_debug_domain_unload", m_mono_debug_domain_unload },
    { "mono-2.0-bdwgc", "mono_debug_enabled", m_mono_debug_enabled },
    { "mono-2.0-bdwgc", "mono_debug_find_method", m_mono_debug_find_method },
    { "mono-2.0-bdwgc", "mono_debug_free_locals", m_mono_debug_free_locals },
    { "mono-2.0-bdwgc", "mono_debug_free_method_jit_info", m_mono_debug_free_method_jit_info },
    { "mono-2.0-bdwgc", "mono_debug_free_source_location", m_mono_debug_free_source_location },
    { "mono-2.0-bdwgc", "mono_debug_get_handle", m_mono_debug_get_handle },
    { "mono-2.0-bdwgc", "mono_debug_il_offset_from_address", m_mono_debug_il_offset_from_address },
    { "mono-2.0-bdwgc", "mono_debug_init", m_mono_debug_init },
    { "mono-2.0-bdwgc", "mono_debug_lookup_locals", m_mono_debug_lookup_locals },
    { "mono-2.0-bdwgc", "mono_debug_lookup_method", m_mono_debug_lookup_method },
    { "mono-2.0-bdwgc", "mono_debug_lookup_method_addresses", m_mono_debug_lookup_method_addresses },
    { "mono-2.0-bdwgc", "mono_debug_lookup_source_location", m_mono_debug_lookup_source_location },
    { "mono-2.0-bdwgc", "mono_debug_lookup_source_location_by_il", m_mono_debug_lookup_source_location_by_il },
    { "mono-2.0-bdwgc", "mono_debug_method_lookup_location", m_mono_debug_method_lookup_location },
    { "mono-2.0-bdwgc", "mono_debug_open_image_from_memory", m_mono_debug_open_image_from_memory },
    { "mono-2.0-bdwgc", "mono_debug_open_mono_symbols", m_mono_debug_open_mono_symbols },
    { "mono-2.0-bdwgc", "mono_debug_print_stack_frame", m_mono_debug_print_stack_frame },
    { "mono-2.0-bdwgc", "mono_debug_print_vars", m_mono_debug_print_vars },
    { "mono-2.0-bdwgc", "mono_debug_remove_method", m_mono_debug_remove_method },
    { "mono-2.0-bdwgc", "mono_debug_symfile_free_location", m_mono_debug_symfile_free_location },
    { "mono-2.0-bdwgc", "mono_debug_symfile_is_loaded", m_mono_debug_symfile_is_loaded },
    { "mono-2.0-bdwgc", "mono_debug_symfile_lookup_locals", m_mono_debug_symfile_lookup_locals },
    { "mono-2.0-bdwgc", "mono_debug_symfile_lookup_location", m_mono_debug_symfile_lookup_location },
    { "mono-2.0-bdwgc", "mono_debug_symfile_lookup_method", m_mono_debug_symfile_lookup_method },
    { "mono-2.0-bdwgc", "mono_debugger_agent_init", m_mono_debugger_agent_init },
    { "mono-2.0-bdwgc", "mono_debugger_agent_parse_options", m_mono_debugger_agent_parse_options },
    { "mono-2.0-bdwgc", "mono_debugger_agent_register_transport", m_mono_debugger_agent_register_transport },
    { "mono-2.0-bdwgc", "mono_debugger_agent_transport_handshake", m_mono_debugger_agent_transport_handshake },
    { "mono-2.0-bdwgc", "mono_debugger_disconnect", m_mono_debugger_disconnect },
    { "mono-2.0-bdwgc", "mono_debugger_get_generate_debug_info", m_mono_debugger_get_generate_debug_info },
    { "mono-2.0-bdwgc", "mono_debugger_insert_breakpoint", m_mono_debugger_insert_breakpoint },
    { "mono-2.0-bdwgc", "mono_debugger_install_attach_detach_callback", m_mono_debugger_install_attach_detach_callback },
    { "mono-2.0-bdwgc", "mono_debugger_method_has_breakpoint", m_mono_debugger_method_has_breakpoint },
    { "mono-2.0-bdwgc", "mono_debugger_run_finally", m_mono_debugger_run_finally },
    { "mono-2.0-bdwgc", "mono_debugger_set_generate_debug_info", m_mono_debugger_set_generate_debug_info },
    { "mono-2.0-bdwgc", "mono_declsec_flags_from_assembly", m_mono_declsec_flags_from_assembly },
    { "mono-2.0-bdwgc", "mono_declsec_flags_from_class", m_mono_declsec_flags_from_class },
    { "mono-2.0-bdwgc", "mono_declsec_flags_from_method", m_mono_declsec_flags_from_method },
    { "mono-2.0-bdwgc", "mono_declsec_get_assembly_action", m_mono_declsec_get_assembly_action },
    { "mono-2.0-bdwgc", "mono_declsec_get_class_action", m_mono_declsec_get_class_action },
    { "mono-2.0-bdwgc", "mono_declsec_get_demands", m_mono_declsec_get_demands },
    { "mono-2.0-bdwgc", "mono_declsec_get_inheritdemands_class", m_mono_declsec_get_inheritdemands_class },
    { "mono-2.0-bdwgc", "mono_declsec_get_inheritdemands_method", m_mono_declsec_get_inheritdemands_method },
    { "mono-2.0-bdwgc", "mono_declsec_get_linkdemands", m_mono_declsec_get_linkdemands },
    { "mono-2.0-bdwgc", "mono_declsec_get_method_action", m_mono_declsec_get_method_action },
    { "mono-2.0-bdwgc", "mono_digest_get_public_token", m_mono_digest_get_public_token },
    { "mono-2.0-bdwgc", "mono_disasm_code", m_mono_disasm_code },
    { "mono-2.0-bdwgc", "mono_disasm_code_one", m_mono_disasm_code_one },
    { "mono-2.0-bdwgc", "mono_dl_fallback_register", m_mono_dl_fallback_register },
    { "mono-2.0-bdwgc", "mono_dl_fallback_unregister", m_mono_dl_fallback_unregister },
    { "mono-2.0-bdwgc", "mono_dllmap_insert", m_mono_dllmap_insert },
    { "mono-2.0-bdwgc", "mono_domain_assembly_foreach", m_mono_domain_assembly_foreach },
    { "mono-2.0-bdwgc", "mono_domain_assembly_open", m_mono_domain_assembly_open },
    { "mono-2.0-bdwgc", "mono_domain_create", m_mono_domain_create },
    { "mono-2.0-bdwgc", "mono_domain_create_appdomain", m_mono_domain_create_appdomain },
    { "mono-2.0-bdwgc", "mono_domain_ensure_entry_assembly", m_mono_domain_ensure_entry_assembly },
    { "mono-2.0-bdwgc", "mono_domain_finalize", m_mono_domain_finalize },
    { "mono-2.0-bdwgc", "mono_domain_foreach", m_mono_domain_foreach },
    { "mono-2.0-bdwgc", "mono_domain_free", m_mono_domain_free },
    { "mono-2.0-bdwgc", "mono_domain_from_appdomain", m_mono_domain_from_appdomain },
    { "mono-2.0-bdwgc", "mono_domain_get", m_mono_domain_get },
    { "mono-2.0-bdwgc", "mono_domain_get_by_id", m_mono_domain_get_by_id },
    { "mono-2.0-bdwgc", "mono_domain_get_friendly_name", m_mono_domain_get_friendly_name },
    { "mono-2.0-bdwgc", "mono_domain_get_id", m_mono_domain_get_id },
    { "mono-2.0-bdwgc", "mono_domain_has_type_resolve", m_mono_domain_has_type_resolve },
    { "mono-2.0-bdwgc", "mono_domain_is_unloading", m_mono_domain_is_unloading },
    { "mono-2.0-bdwgc", "mono_domain_jit_foreach", m_mono_domain_jit_foreach },
    { "mono-2.0-bdwgc", "mono_domain_owns_vtable_slot", m_mono_domain_owns_vtable_slot },
    { "mono-2.0-bdwgc", "mono_domain_set", m_mono_domain_set },
    { "mono-2.0-bdwgc", "mono_domain_set_config", m_mono_domain_set_config },
    { "mono-2.0-bdwgc", "mono_domain_set_internal", m_mono_domain_set_internal },
    { "mono-2.0-bdwgc", "mono_domain_try_type_resolve", m_mono_domain_try_type_resolve },
    { "mono-2.0-bdwgc", "mono_domain_try_unload", m_mono_domain_try_unload },
    { "mono-2.0-bdwgc", "mono_domain_unload", m_mono_domain_unload },
    { "mono-2.0-bdwgc", "mono_ee_api_version", m_mono_ee_api_version },
    { "mono-2.0-bdwgc", "mono_ee_interp_init", m_mono_ee_interp_init },
    { "mono-2.0-bdwgc", "mono_environment_exitcode_get", m_mono_environment_exitcode_get },
    { "mono-2.0-bdwgc", "mono_environment_exitcode_set", m_mono_environment_exitcode_set },
    { "mono-2.0-bdwgc", "mono_error_cleanup", m_mono_error_cleanup },
    { "mono-2.0-bdwgc", "mono_error_get_error_code", m_mono_error_get_error_code },
    { "mono-2.0-bdwgc", "mono_error_get_message", m_mono_error_get_message },
    { "mono-2.0-bdwgc", "mono_error_init", m_mono_error_init },
    { "mono-2.0-bdwgc", "mono_error_init_flags", m_mono_error_init_flags },
    { "mono-2.0-bdwgc", "mono_error_ok", m_mono_error_ok },
    { "mono-2.0-bdwgc", "mono_escape_uri_string", m_mono_escape_uri_string },
    { "mono-2.0-bdwgc", "mono_event_get_add_method", m_mono_event_get_add_method },
    { "mono-2.0-bdwgc", "mono_event_get_flags", m_mono_event_get_flags },
    { "mono-2.0-bdwgc", "mono_event_get_name", m_mono_event_get_name },
    { "mono-2.0-bdwgc", "mono_event_get_object", m_mono_event_get_object },
    { "mono-2.0-bdwgc", "mono_event_get_parent", m_mono_event_get_parent },
    { "mono-2.0-bdwgc", "mono_event_get_raise_method", m_mono_event_get_raise_method },
    { "mono-2.0-bdwgc", "mono_event_get_remove_method", m_mono_event_get_remove_method },
    { "mono-2.0-bdwgc", "mono_exception_from_name", m_mono_exception_from_name },
    { "mono-2.0-bdwgc", "mono_exception_from_name_domain", m_mono_exception_from_name_domain },
    { "mono-2.0-bdwgc", "mono_exception_from_name_msg", m_mono_exception_from_name_msg },
    { "mono-2.0-bdwgc", "mono_exception_from_name_two_strings", m_mono_exception_from_name_two_strings },
    { "mono-2.0-bdwgc", "mono_exception_from_token", m_mono_exception_from_token },
    { "mono-2.0-bdwgc", "mono_exception_from_token_two_strings", m_mono_exception_from_token_two_strings },
    { "mono-2.0-bdwgc", "mono_exception_walk_trace", m_mono_exception_walk_trace },
    { "mono-2.0-bdwgc", "mono_field_from_token", m_mono_field_from_token },
    { "mono-2.0-bdwgc", "mono_field_full_name", m_mono_field_full_name },
    { "mono-2.0-bdwgc", "mono_field_get_data", m_mono_field_get_data },
    { "mono-2.0-bdwgc", "mono_field_get_flags", m_mono_field_get_flags },
    { "mono-2.0-bdwgc", "mono_field_get_name", m_mono_field_get_name },
    { "mono-2.0-bdwgc", "mono_field_get_object", m_mono_field_get_object },
    { "mono-2.0-bdwgc", "mono_field_get_offset", m_mono_field_get_offset },
    { "mono-2.0-bdwgc", "mono_field_get_parent", m_mono_field_get_parent },
    { "mono-2.0-bdwgc", "mono_field_get_type", m_mono_field_get_type },
    { "mono-2.0-bdwgc", "mono_field_get_value", m_mono_field_get_value },
    { "mono-2.0-bdwgc", "mono_field_get_value_object", m_mono_field_get_value_object },
    { "mono-2.0-bdwgc", "mono_field_set_value", m_mono_field_set_value },
    { "mono-2.0-bdwgc", "mono_field_static_get_value", m_mono_field_static_get_value },
    { "mono-2.0-bdwgc", "mono_field_static_set_value", m_mono_field_static_set_value },
    { "mono-2.0-bdwgc", "mono_file_map", m_mono_file_map },
    { "mono-2.0-bdwgc", "mono_file_map_close", m_mono_file_map_close },
    { "mono-2.0-bdwgc", "mono_file_map_error", m_mono_file_map_error },
    { "mono-2.0-bdwgc", "mono_file_map_fd", m_mono_file_map_fd },
    { "mono-2.0-bdwgc", "mono_file_map_fileio", m_mono_file_map_fileio },
    { "mono-2.0-bdwgc", "mono_file_map_open", m_mono_file_map_open },
    { "mono-2.0-bdwgc", "mono_file_map_set_allocator", m_mono_file_map_set_allocator },
    { "mono-2.0-bdwgc", "mono_file_map_size", m_mono_file_map_size },
    { "mono-2.0-bdwgc", "mono_file_unmap", m_mono_file_unmap },
    { "mono-2.0-bdwgc", "mono_file_unmap_fileio", m_mono_file_unmap_fileio },
    { "mono-2.0-bdwgc", "mono_free", m_mono_free },
    { "mono-2.0-bdwgc", "mono_free_bstr", m_mono_free_bstr },
    { "mono-2.0-bdwgc", "mono_free_method", m_mono_free_method },
    { "mono-2.0-bdwgc", "mono_free_verify_list", m_mono_free_verify_list },
    { "mono-2.0-bdwgc", "mono_g_hash_table_destroy", m_mono_g_hash_table_destroy },
    { "mono-2.0-bdwgc", "mono_g_hash_table_find", m_mono_g_hash_table_find },
    { "mono-2.0-bdwgc", "mono_g_hash_table_foreach", m_mono_g_hash_table_foreach },
    { "mono-2.0-bdwgc", "mono_g_hash_table_foreach_remove", m_mono_g_hash_table_foreach_remove },
    { "mono-2.0-bdwgc", "mono_g_hash_table_insert", m_mono_g_hash_table_insert },
    { "mono-2.0-bdwgc", "mono_g_hash_table_lookup", m_mono_g_hash_table_lookup },
    { "mono-2.0-bdwgc", "mono_g_hash_table_lookup_extended", m_mono_g_hash_table_lookup_extended },
    { "mono-2.0-bdwgc", "mono_g_hash_table_new_type", m_mono_g_hash_table_new_type },
    { "mono-2.0-bdwgc", "mono_g_hash_table_print_stats", m_mono_g_hash_table_print_stats },
    { "mono-2.0-bdwgc", "mono_g_hash_table_remove", m_mono_g_hash_table_remove },
    { "mono-2.0-bdwgc", "mono_g_hash_table_replace", m_mono_g_hash_table_replace },
    { "mono-2.0-bdwgc", "mono_g_hash_table_size", m_mono_g_hash_table_size },
    { "mono-2.0-bdwgc", "mono_gc_collect", m_mono_gc_collect },
    { "mono-2.0-bdwgc", "mono_gc_collect_a_little", m_mono_gc_collect_a_little },
    { "mono-2.0-bdwgc", "mono_gc_collection_count", m_mono_gc_collection_count },
    { "mono-2.0-bdwgc", "mono_gc_finalize_notify", m_mono_gc_finalize_notify },
    { "mono-2.0-bdwgc", "mono_gc_get_generation", m_mono_gc_get_generation },
    { "mono-2.0-bdwgc", "mono_gc_get_heap_size", m_mono_gc_get_heap_size },
    { "mono-2.0-bdwgc", "mono_gc_get_max_time_slice_ns", m_mono_gc_get_max_time_slice_ns },
    { "mono-2.0-bdwgc", "mono_gc_get_used_size", m_mono_gc_get_used_size },
    { "mono-2.0-bdwgc", "mono_gc_init_finalizer_thread", m_mono_gc_init_finalizer_thread },
    { "mono-2.0-bdwgc", "mono_gc_invoke_finalizers", m_mono_gc_invoke_finalizers },
    { "mono-2.0-bdwgc", "mono_gc_is_incremental", m_mono_gc_is_incremental },
    { "mono-2.0-bdwgc", "mono_gc_max_generation", m_mono_gc_max_generation },
    { "mono-2.0-bdwgc", "mono_gc_pending_finalizers", m_mono_gc_pending_finalizers },
    { "mono-2.0-bdwgc", "mono_gc_reference_queue_add", m_mono_gc_reference_queue_add },
    { "mono-2.0-bdwgc", "mono_gc_reference_queue_free", m_mono_gc_reference_queue_free },
    { "mono-2.0-bdwgc", "mono_gc_reference_queue_new", m_mono_gc_reference_queue_new },
    { "mono-2.0-bdwgc", "mono_gc_register_finalizer_callbacks", m_mono_gc_register_finalizer_callbacks },
    { "mono-2.0-bdwgc", "mono_gc_register_root", m_mono_gc_register_root },
    { "mono-2.0-bdwgc", "mono_gc_set_incremental", m_mono_gc_set_incremental },
    { "mono-2.0-bdwgc", "mono_gc_set_max_time_slice_ns", m_mono_gc_set_max_time_slice_ns },
    { "mono-2.0-bdwgc", "mono_gc_start_incremental_collection", m_mono_gc_start_incremental_collection },
    { "mono-2.0-bdwgc", "mono_gc_toggleref_add", m_mono_gc_toggleref_add },
    { "mono-2.0-bdwgc", "mono_gc_toggleref_register_callback", m_mono_gc_toggleref_register_callback },
    { "mono-2.0-bdwgc", "mono_gc_walk_heap", m_mono_gc_walk_heap },
    { "mono-2.0-bdwgc", "mono_gc_wbarrier_arrayref_copy", m_mono_gc_wbarrier_arrayref_copy },
    { "mono-2.0-bdwgc", "mono_gc_wbarrier_generic_nostore", m_mono_gc_wbarrier_generic_nostore },
    { "mono-2.0-bdwgc", "mono_gc_wbarrier_generic_store", m_mono_gc_wbarrier_generic_store },
    { "mono-2.0-bdwgc", "mono_gc_wbarrier_generic_store_atomic", m_mono_gc_wbarrier_generic_store_atomic },
    { "mono-2.0-bdwgc", "mono_gc_wbarrier_object_copy", m_mono_gc_wbarrier_object_copy },
    { "mono-2.0-bdwgc", "mono_gc_wbarrier_set_arrayref", m_mono_gc_wbarrier_set_arrayref },
    { "mono-2.0-bdwgc", "mono_gc_wbarrier_set_field", m_mono_gc_wbarrier_set_field },
    { "mono-2.0-bdwgc", "mono_gc_wbarrier_value_copy", m_mono_gc_wbarrier_value_copy },
    { "mono-2.0-bdwgc", "mono_gchandle_free", m_mono_gchandle_free },
    { "mono-2.0-bdwgc", "mono_gchandle_free_v2", m_mono_gchandle_free_v2 },
    { "mono-2.0-bdwgc", "mono_gchandle_get_target", m_mono_gchandle_get_target },
    { "mono-2.0-bdwgc", "mono_gchandle_get_target_v2", m_mono_gchandle_get_target_v2 },
    { "mono-2.0-bdwgc", "mono_gchandle_is_in_domain", m_mono_gchandle_is_in_domain },
    { "mono-2.0-bdwgc", "mono_gchandle_is_in_domain_v2", m_mono_gchandle_is_in_domain_v2 },
    { "mono-2.0-bdwgc", "mono_gchandle_new", m_mono_gchandle_new },
    { "mono-2.0-bdwgc", "mono_gchandle_new_v2", m_mono_gchandle_new_v2 },
    { "mono-2.0-bdwgc", "mono_gchandle_new_weakref", m_mono_gchandle_new_weakref },
    { "mono-2.0-bdwgc", "mono_gchandle_new_weakref_v2", m_mono_gchandle_new_weakref_v2 },
    { "mono-2.0-bdwgc", "mono_get_array_class", m_mono_get_array_class },
    { "mono-2.0-bdwgc", "mono_get_boolean_class", m_mono_get_boolean_class },
    { "mono-2.0-bdwgc", "mono_get_byte_class", m_mono_get_byte_class },
    { "mono-2.0-bdwgc", "mono_get_char_class", m_mono_get_char_class },
    { "mono-2.0-bdwgc", "mono_get_config_dir", m_mono_get_config_dir },
    { "mono-2.0-bdwgc", "mono_get_corlib", m_mono_get_corlib },
    { "mono-2.0-bdwgc", "mono_get_dbnull_object", m_mono_get_dbnull_object },
    { "mono-2.0-bdwgc", "mono_get_delegate_begin_invoke", m_mono_get_delegate_begin_invoke },
    { "mono-2.0-bdwgc", "mono_get_delegate_end_invoke", m_mono_get_delegate_end_invoke },
    { "mono-2.0-bdwgc", "mono_get_delegate_invoke", m_mono_get_delegate_invoke },
    { "mono-2.0-bdwgc", "mono_get_double_class", m_mono_get_double_class },
    { "mono-2.0-bdwgc", "mono_get_enum_class", m_mono_get_enum_class },
    { "mono-2.0-bdwgc", "mono_get_exception_appdomain_unloaded", m_mono_get_exception_appdomain_unloaded },
    { "mono-2.0-bdwgc", "mono_get_exception_argument", m_mono_get_exception_argument },
    { "mono-2.0-bdwgc", "mono_get_exception_argument_null", m_mono_get_exception_argument_null },
    { "mono-2.0-bdwgc", "mono_get_exception_argument_out_of_range", m_mono_get_exception_argument_out_of_range },
    { "mono-2.0-bdwgc", "mono_get_exception_arithmetic", m_mono_get_exception_arithmetic },
    { "mono-2.0-bdwgc", "mono_get_exception_array_type_mismatch", m_mono_get_exception_array_type_mismatch },
    { "mono-2.0-bdwgc", "mono_get_exception_bad_image_format", m_mono_get_exception_bad_image_format },
    { "mono-2.0-bdwgc", "mono_get_exception_bad_image_format2", m_mono_get_exception_bad_image_format2 },
    { "mono-2.0-bdwgc", "mono_get_exception_cannot_unload_appdomain", m_mono_get_exception_cannot_unload_appdomain },
    { "mono-2.0-bdwgc", "mono_get_exception_class", m_mono_get_exception_class },
    { "mono-2.0-bdwgc", "mono_get_exception_divide_by_zero", m_mono_get_exception_divide_by_zero },
    { "mono-2.0-bdwgc", "mono_get_exception_execution_engine", m_mono_get_exception_execution_engine },
    { "mono-2.0-bdwgc", "mono_get_exception_field_access", m_mono_get_exception_field_access },
    { "mono-2.0-bdwgc", "mono_get_exception_file_not_found", m_mono_get_exception_file_not_found },
    { "mono-2.0-bdwgc", "mono_get_exception_file_not_found2", m_mono_get_exception_file_not_found2 },
    { "mono-2.0-bdwgc", "mono_get_exception_index_out_of_range", m_mono_get_exception_index_out_of_range },
    { "mono-2.0-bdwgc", "mono_get_exception_invalid_cast", m_mono_get_exception_invalid_cast },
    { "mono-2.0-bdwgc", "mono_get_exception_invalid_operation", m_mono_get_exception_invalid_operation },
    { "mono-2.0-bdwgc", "mono_get_exception_io", m_mono_get_exception_io },
    { "mono-2.0-bdwgc", "mono_get_exception_method_access", m_mono_get_exception_method_access },
    { "mono-2.0-bdwgc", "mono_get_exception_missing_field", m_mono_get_exception_missing_field },
    { "mono-2.0-bdwgc", "mono_get_exception_missing_method", m_mono_get_exception_missing_method },
    { "mono-2.0-bdwgc", "mono_get_exception_not_implemented", m_mono_get_exception_not_implemented },
    { "mono-2.0-bdwgc", "mono_get_exception_not_supported", m_mono_get_exception_not_supported },
    { "mono-2.0-bdwgc", "mono_get_exception_null_reference", m_mono_get_exception_null_reference },
    { "mono-2.0-bdwgc", "mono_get_exception_out_of_memory", m_mono_get_exception_out_of_memory },
    { "mono-2.0-bdwgc", "mono_get_exception_overflow", m_mono_get_exception_overflow },
    { "mono-2.0-bdwgc", "mono_get_exception_reflection_type_load", m_mono_get_exception_reflection_type_load },
    { "mono-2.0-bdwgc", "mono_get_exception_runtime_wrapped", m_mono_get_exception_runtime_wrapped },
    { "mono-2.0-bdwgc", "mono_get_exception_security", m_mono_get_exception_security },
    { "mono-2.0-bdwgc", "mono_get_exception_serialization", m_mono_get_exception_serialization },
    { "mono-2.0-bdwgc", "mono_get_exception_stack_overflow", m_mono_get_exception_stack_overflow },
    { "mono-2.0-bdwgc", "mono_get_exception_synchronization_lock", m_mono_get_exception_synchronization_lock },
    { "mono-2.0-bdwgc", "mono_get_exception_thread_abort", m_mono_get_exception_thread_abort },
    { "mono-2.0-bdwgc", "mono_get_exception_thread_interrupted", m_mono_get_exception_thread_interrupted },
    { "mono-2.0-bdwgc", "mono_get_exception_thread_state", m_mono_get_exception_thread_state },
    { "mono-2.0-bdwgc", "mono_get_exception_type_initialization", m_mono_get_exception_type_initialization },
    { "mono-2.0-bdwgc", "mono_get_exception_type_load", m_mono_get_exception_type_load },
    { "mono-2.0-bdwgc", "mono_get_inflated_method", m_mono_get_inflated_method },
    { "mono-2.0-bdwgc", "mono_get_int16_class", m_mono_get_int16_class },
    { "mono-2.0-bdwgc", "mono_get_int32_class", m_mono_get_int32_class },
    { "mono-2.0-bdwgc", "mono_get_int64_class", m_mono_get_int64_class },
    { "mono-2.0-bdwgc", "mono_get_intptr_class", m_mono_get_intptr_class },
    { "mono-2.0-bdwgc", "mono_get_machine_config", m_mono_get_machine_config },
    { "mono-2.0-bdwgc", "mono_get_method", m_mono_get_method },
    { "mono-2.0-bdwgc", "mono_get_method_constrained", m_mono_get_method_constrained },
    { "mono-2.0-bdwgc", "mono_get_method_full", m_mono_get_method_full },
    { "mono-2.0-bdwgc", "mono_get_object_class", m_mono_get_object_class },
    { "mono-2.0-bdwgc", "mono_get_root_domain", m_mono_get_root_domain },
    { "mono-2.0-bdwgc", "mono_get_runtime_build_info", m_mono_get_runtime_build_info },
    { "mono-2.0-bdwgc", "mono_get_sbyte_class", m_mono_get_sbyte_class },
    { "mono-2.0-bdwgc", "mono_get_single_class", m_mono_get_single_class },
    { "mono-2.0-bdwgc", "mono_get_string_class", m_mono_get_string_class },
    { "mono-2.0-bdwgc", "mono_get_thread_class", m_mono_get_thread_class },
    { "mono-2.0-bdwgc", "mono_get_uint16_class", m_mono_get_uint16_class },
    { "mono-2.0-bdwgc", "mono_get_uint32_class", m_mono_get_uint32_class },
    { "mono-2.0-bdwgc", "mono_get_uint64_class", m_mono_get_uint64_class },
    { "mono-2.0-bdwgc", "mono_get_uintptr_class", m_mono_get_uintptr_class },
    { "mono-2.0-bdwgc", "mono_get_void_class", m_mono_get_void_class },
    { "mono-2.0-bdwgc", "mono_guid_to_string", m_mono_guid_to_string },
    { "mono-2.0-bdwgc", "mono_guid_to_string_minimal", m_mono_guid_to_string_minimal },
    { "mono-2.0-bdwgc", "mono_hazard_pointer_get", m_mono_hazard_pointer_get },
    { "mono-2.0-bdwgc", "mono_icall_table_init", m_mono_icall_table_init },
    { "mono-2.0-bdwgc", "mono_image_add_to_name_cache", m_mono_image_add_to_name_cache },
    { "mono-2.0-bdwgc", "mono_image_addref", m_mono_image_addref },
    { "mono-2.0-bdwgc", "mono_image_close", m_mono_image_close },
    { "mono-2.0-bdwgc", "mono_image_ensure_section", m_mono_image_ensure_section },
    { "mono-2.0-bdwgc", "mono_image_ensure_section_idx", m_mono_image_ensure_section_idx },
    { "mono-2.0-bdwgc", "mono_image_fixup_vtable", m_mono_image_fixup_vtable },
    { "mono-2.0-bdwgc", "mono_image_get_assembly", m_mono_image_get_assembly },
    { "mono-2.0-bdwgc", "mono_image_get_entry_point", m_mono_image_get_entry_point },
    { "mono-2.0-bdwgc", "mono_image_get_filename", m_mono_image_get_filename },
    { "mono-2.0-bdwgc", "mono_image_get_guid", m_mono_image_get_guid },
    { "mono-2.0-bdwgc", "mono_image_get_name", m_mono_image_get_name },
    { "mono-2.0-bdwgc", "mono_image_get_public_key", m_mono_image_get_public_key },
    { "mono-2.0-bdwgc", "mono_image_get_resource", m_mono_image_get_resource },
    { "mono-2.0-bdwgc", "mono_image_get_strong_name", m_mono_image_get_strong_name },
    { "mono-2.0-bdwgc", "mono_image_get_table_info", m_mono_image_get_table_info },
    { "mono-2.0-bdwgc", "mono_image_get_table_rows", m_mono_image_get_table_rows },
    { "mono-2.0-bdwgc", "mono_image_has_authenticode_entry", m_mono_image_has_authenticode_entry },
    { "mono-2.0-bdwgc", "mono_image_init", m_mono_image_init },
    { "mono-2.0-bdwgc", "mono_image_init_name_cache", m_mono_image_init_name_cache },
    { "mono-2.0-bdwgc", "mono_image_is_dynamic", m_mono_image_is_dynamic },
    { "mono-2.0-bdwgc", "mono_image_load_file_for_image", m_mono_image_load_file_for_image },
    { "mono-2.0-bdwgc", "mono_image_load_module", m_mono_image_load_module },
    { "mono-2.0-bdwgc", "mono_image_loaded", m_mono_image_loaded },
    { "mono-2.0-bdwgc", "mono_image_loaded_by_guid", m_mono_image_loaded_by_guid },
    { "mono-2.0-bdwgc", "mono_image_loaded_by_guid_full", m_mono_image_loaded_by_guid_full },
    { "mono-2.0-bdwgc", "mono_image_loaded_full", m_mono_image_loaded_full },
    { "mono-2.0-bdwgc", "mono_image_lookup_resource", m_mono_image_lookup_resource },
    { "mono-2.0-bdwgc", "mono_image_open", m_mono_image_open },
    { "mono-2.0-bdwgc", "mono_image_open_from_data", m_mono_image_open_from_data },
    { "mono-2.0-bdwgc", "mono_image_open_from_data_alc", m_mono_image_open_from_data_alc },
    { "mono-2.0-bdwgc", "mono_image_open_from_data_full", m_mono_image_open_from_data_full },
    { "mono-2.0-bdwgc", "mono_image_open_from_data_with_name", m_mono_image_open_from_data_with_name },
    { "mono-2.0-bdwgc", "mono_image_open_full", m_mono_image_open_full },
    { "mono-2.0-bdwgc", "mono_image_rva_map", m_mono_image_rva_map },
    { "mono-2.0-bdwgc", "mono_image_strerror", m_mono_image_strerror },
    { "mono-2.0-bdwgc", "mono_image_strong_name_position", m_mono_image_strong_name_position },
    { "mono-2.0-bdwgc", "mono_images_cleanup", m_mono_images_cleanup },
    { "mono-2.0-bdwgc", "mono_images_init", m_mono_images_init },
    { "mono-2.0-bdwgc", "mono_init", m_mono_init },
    { "mono-2.0-bdwgc", "mono_init_from_assembly", m_mono_init_from_assembly },
    { "mono-2.0-bdwgc", "mono_init_version", m_mono_init_version },
    { "mono-2.0-bdwgc", "mono_install_assembly_load_hook", m_mono_install_assembly_load_hook },
    { "mono-2.0-bdwgc", "mono_install_assembly_postload_refonly_search_hook", m_mono_install_assembly_postload_refonly_search_hook },
    { "mono-2.0-bdwgc", "mono_install_assembly_postload_search_hook", m_mono_install_assembly_postload_search_hook },
    { "mono-2.0-bdwgc", "mono_install_assembly_preload_hook", m_mono_install_assembly_preload_hook },
    { "mono-2.0-bdwgc", "mono_install_assembly_preload_hook_v3", m_mono_install_assembly_preload_hook_v3 },
    { "mono-2.0-bdwgc", "mono_install_assembly_refonly_preload_hook", m_mono_install_assembly_refonly_preload_hook },
    { "mono-2.0-bdwgc", "mono_install_assembly_refonly_search_hook", m_mono_install_assembly_refonly_search_hook },
    { "mono-2.0-bdwgc", "mono_install_assembly_search_hook", m_mono_install_assembly_search_hook },
    { "mono-2.0-bdwgc", "mono_install_ftnptr_eh_callback", m_mono_install_ftnptr_eh_callback },
    { "mono-2.0-bdwgc", "mono_install_load_aot_data_hook", m_mono_install_load_aot_data_hook },
    { "mono-2.0-bdwgc", "mono_install_runtime_cleanup", m_mono_install_runtime_cleanup },
    { "mono-2.0-bdwgc", "mono_install_unhandled_exception_hook", m_mono_install_unhandled_exception_hook },
    { "mono-2.0-bdwgc", "mono_is_debugger_attached", m_mono_is_debugger_attached },
    { "mono-2.0-bdwgc", "mono_jit_aot_compiling", m_mono_jit_aot_compiling },
    { "mono-2.0-bdwgc", "mono_jit_cleanup", m_mono_jit_cleanup },
    { "mono-2.0-bdwgc", "mono_jit_exec", m_mono_jit_exec },
    { "mono-2.0-bdwgc", "mono_jit_info_get_code_size", m_mono_jit_info_get_code_size },
    { "mono-2.0-bdwgc", "mono_jit_info_get_code_start", m_mono_jit_info_get_code_start },
    { "mono-2.0-bdwgc", "mono_jit_info_get_method", m_mono_jit_info_get_method },
    { "mono-2.0-bdwgc", "mono_jit_info_table_find", m_mono_jit_info_table_find },
    { "mono-2.0-bdwgc", "mono_jit_init", m_mono_jit_init },
    { "mono-2.0-bdwgc", "mono_jit_init_version", m_mono_jit_init_version },
    { "mono-2.0-bdwgc", "mono_jit_init_version_for_test_only", m_mono_jit_init_version_for_test_only },
    { "mono-2.0-bdwgc", "mono_jit_parse_options", m_mono_jit_parse_options },
    { "mono-2.0-bdwgc", "mono_jit_set_aot_mode", m_mono_jit_set_aot_mode },
    { "mono-2.0-bdwgc", "mono_jit_set_aot_only", m_mono_jit_set_aot_only },
    { "mono-2.0-bdwgc", "mono_jit_set_domain", m_mono_jit_set_domain },
    { "mono-2.0-bdwgc", "mono_jit_set_trace_options", m_mono_jit_set_trace_options },
    { "mono-2.0-bdwgc", "mono_jit_thread_attach", m_mono_jit_thread_attach },
    { "mono-2.0-bdwgc", "mono_ldstr", m_mono_ldstr },
    { "mono-2.0-bdwgc", "mono_ldtoken", m_mono_ldtoken },
    { "mono-2.0-bdwgc", "mono_lls_find", m_mono_lls_find },
    { "mono-2.0-bdwgc", "mono_lls_get_hazardous_pointer_with_mask", m_mono_lls_get_hazardous_pointer_with_mask },
    { "mono-2.0-bdwgc", "mono_lls_init", m_mono_lls_init },
    { "mono-2.0-bdwgc", "mono_lls_insert", m_mono_lls_insert },
    { "mono-2.0-bdwgc", "mono_lls_remove", m_mono_lls_remove },
    { "mono-2.0-bdwgc", "mono_load_remote_field", m_mono_load_remote_field },
    { "mono-2.0-bdwgc", "mono_load_remote_field_new", m_mono_load_remote_field_new },
    { "mono-2.0-bdwgc", "mono_loader_save_bundled_library", m_mono_loader_save_bundled_library },
    { "mono-2.0-bdwgc", "mono_lock_free_alloc", m_mono_lock_free_alloc },
    { "mono-2.0-bdwgc", "mono_lock_free_allocator_check_consistency", m_mono_lock_free_allocator_check_consistency },
    { "mono-2.0-bdwgc", "mono_lock_free_allocator_init_allocator", m_mono_lock_free_allocator_init_allocator },
    { "mono-2.0-bdwgc", "mono_lock_free_allocator_init_size_class", m_mono_lock_free_allocator_init_size_class },
    { "mono-2.0-bdwgc", "mono_lock_free_free", m_mono_lock_free_free },
    { "mono-2.0-bdwgc", "mono_lock_free_queue_dequeue", m_mono_lock_free_queue_dequeue },
    { "mono-2.0-bdwgc", "mono_lock_free_queue_enqueue", m_mono_lock_free_queue_enqueue },
    { "mono-2.0-bdwgc", "mono_lock_free_queue_init", m_mono_lock_free_queue_init },
    { "mono-2.0-bdwgc", "mono_lock_free_queue_node_init", m_mono_lock_free_queue_node_init },
    { "mono-2.0-bdwgc", "mono_lock_free_queue_node_unpoison", m_mono_lock_free_queue_node_unpoison },
    { "mono-2.0-bdwgc", "mono_locks_dump", m_mono_locks_dump },
    { "mono-2.0-bdwgc", "mono_lookup_icall_symbol", m_mono_lookup_icall_symbol },
    { "mono-2.0-bdwgc", "mono_lookup_internal_call", m_mono_lookup_internal_call },
    { "mono-2.0-bdwgc", "mono_lookup_pinvoke_call", m_mono_lookup_pinvoke_call },
    { "mono-2.0-bdwgc", "mono_main", m_mono_main },
    { "mono-2.0-bdwgc", "mono_marshal_ilgen_init", m_mono_marshal_ilgen_init },
    { "mono-2.0-bdwgc", "mono_marshal_set_last_error", m_mono_marshal_set_last_error },
    { "mono-2.0-bdwgc", "mono_marshal_string_to_utf16", m_mono_marshal_string_to_utf16 },
    { "mono-2.0-bdwgc", "mono_md5_final", m_mono_md5_final },
    { "mono-2.0-bdwgc", "mono_md5_get_digest", m_mono_md5_get_digest },
    { "mono-2.0-bdwgc", "mono_md5_get_digest_from_file", m_mono_md5_get_digest_from_file },
    { "mono-2.0-bdwgc", "mono_md5_init", m_mono_md5_init },
    { "mono-2.0-bdwgc", "mono_md5_update", m_mono_md5_update },
    { "mono-2.0-bdwgc", "mono_mem_account_register_counters", m_mono_mem_account_register_counters },
    { "mono-2.0-bdwgc", "mono_mem_account_type_name", m_mono_mem_account_type_name },
    { "mono-2.0-bdwgc", "mono_mempool_alloc", m_mono_mempool_alloc },
    { "mono-2.0-bdwgc", "mono_mempool_alloc0", m_mono_mempool_alloc0 },
    { "mono-2.0-bdwgc", "mono_mempool_contains_addr", m_mono_mempool_contains_addr },
    { "mono-2.0-bdwgc", "mono_mempool_destroy", m_mono_mempool_destroy },
    { "mono-2.0-bdwgc", "mono_mempool_foreach_block", m_mono_mempool_foreach_block },
    { "mono-2.0-bdwgc", "mono_mempool_get_allocated", m_mono_mempool_get_allocated },
    { "mono-2.0-bdwgc", "mono_mempool_invalidate", m_mono_mempool_invalidate },
    { "mono-2.0-bdwgc", "mono_mempool_new", m_mono_mempool_new },
    { "mono-2.0-bdwgc", "mono_mempool_new_size", m_mono_mempool_new_size },
    { "mono-2.0-bdwgc", "mono_mempool_stats", m_mono_mempool_stats },
    { "mono-2.0-bdwgc", "mono_mempool_strdup", m_mono_mempool_strdup },
    { "mono-2.0-bdwgc", "mono_metadata_blob_heap", m_mono_metadata_blob_heap },
    { "mono-2.0-bdwgc", "mono_metadata_cleanup", m_mono_metadata_cleanup },
    { "mono-2.0-bdwgc", "mono_metadata_compute_size", m_mono_metadata_compute_size },
    { "mono-2.0-bdwgc", "mono_metadata_custom_attrs_from_index", m_mono_metadata_custom_attrs_from_index },
    { "mono-2.0-bdwgc", "mono_metadata_declsec_from_index", m_mono_metadata_declsec_from_index },
    { "mono-2.0-bdwgc", "mono_metadata_decode_blob_size", m_mono_metadata_decode_blob_size },
    { "mono-2.0-bdwgc", "mono_metadata_decode_row", m_mono_metadata_decode_row },
    { "mono-2.0-bdwgc", "mono_metadata_decode_row_col", m_mono_metadata_decode_row_col },
    { "mono-2.0-bdwgc", "mono_metadata_decode_signed_value", m_mono_metadata_decode_signed_value },
    { "mono-2.0-bdwgc", "mono_metadata_decode_table_row", m_mono_metadata_decode_table_row },
    { "mono-2.0-bdwgc", "mono_metadata_decode_table_row_col", m_mono_metadata_decode_table_row_col },
    { "mono-2.0-bdwgc", "mono_metadata_decode_value", m_mono_metadata_decode_value },
    { "mono-2.0-bdwgc", "mono_metadata_encode_value", m_mono_metadata_encode_value },
    { "mono-2.0-bdwgc", "mono_metadata_events_from_typedef", m_mono_metadata_events_from_typedef },
    { "mono-2.0-bdwgc", "mono_metadata_field_info", m_mono_metadata_field_info },
    { "mono-2.0-bdwgc", "mono_metadata_field_info_with_mempool", m_mono_metadata_field_info_with_mempool },
    { "mono-2.0-bdwgc", "mono_metadata_free_array", m_mono_metadata_free_array },
    { "mono-2.0-bdwgc", "mono_metadata_free_inflated_signature", m_mono_metadata_free_inflated_signature },
    { "mono-2.0-bdwgc", "mono_metadata_free_marshal_spec", m_mono_metadata_free_marshal_spec },
    { "mono-2.0-bdwgc", "mono_metadata_free_method_signature", m_mono_metadata_free_method_signature },
    { "mono-2.0-bdwgc", "mono_metadata_free_mh", m_mono_metadata_free_mh },
    { "mono-2.0-bdwgc", "mono_metadata_free_type", m_mono_metadata_free_type },
    { "mono-2.0-bdwgc", "mono_metadata_generic_class_foreach", m_mono_metadata_generic_class_foreach },
    { "mono-2.0-bdwgc", "mono_metadata_generic_class_is_valuetype", m_mono_metadata_generic_class_is_valuetype },
    { "mono-2.0-bdwgc", "mono_metadata_get_constant_index", m_mono_metadata_get_constant_index },
    { "mono-2.0-bdwgc", "mono_metadata_get_generic_param_row", m_mono_metadata_get_generic_param_row },
    { "mono-2.0-bdwgc", "mono_metadata_get_inflated_signature", m_mono_metadata_get_inflated_signature },
    { "mono-2.0-bdwgc", "mono_metadata_get_marshal_info", m_mono_metadata_get_marshal_info },
    { "mono-2.0-bdwgc", "mono_metadata_guid_heap", m_mono_metadata_guid_heap },
    { "mono-2.0-bdwgc", "mono_metadata_implmap_from_method", m_mono_metadata_implmap_from_method },
    { "mono-2.0-bdwgc", "mono_metadata_init", m_mono_metadata_init },
    { "mono-2.0-bdwgc", "mono_metadata_interfaces_from_typedef", m_mono_metadata_interfaces_from_typedef },
    { "mono-2.0-bdwgc", "mono_metadata_load_generic_param_constraints_checked", m_mono_metadata_load_generic_param_constraints_checked },
    { "mono-2.0-bdwgc", "mono_metadata_load_generic_params", m_mono_metadata_load_generic_params },
    { "mono-2.0-bdwgc", "mono_metadata_locate", m_mono_metadata_locate },
    { "mono-2.0-bdwgc", "mono_metadata_locate_token", m_mono_metadata_locate_token },
    { "mono-2.0-bdwgc", "mono_metadata_methods_from_event", m_mono_metadata_methods_from_event },
    { "mono-2.0-bdwgc", "mono_metadata_methods_from_property", m_mono_metadata_methods_from_property },
    { "mono-2.0-bdwgc", "mono_metadata_nested_in_typedef", m_mono_metadata_nested_in_typedef },
    { "mono-2.0-bdwgc", "mono_metadata_nesting_typedef", m_mono_metadata_nesting_typedef },
    { "mono-2.0-bdwgc", "mono_metadata_packing_from_typedef", m_mono_metadata_packing_from_typedef },
    { "mono-2.0-bdwgc", "mono_metadata_parse_array", m_mono_metadata_parse_array },
    { "mono-2.0-bdwgc", "mono_metadata_parse_custom_mod", m_mono_metadata_parse_custom_mod },
    { "mono-2.0-bdwgc", "mono_metadata_parse_field_type", m_mono_metadata_parse_field_type },
    { "mono-2.0-bdwgc", "mono_metadata_parse_marshal_spec", m_mono_metadata_parse_marshal_spec },
    { "mono-2.0-bdwgc", "mono_metadata_parse_method_signature", m_mono_metadata_parse_method_signature },
    { "mono-2.0-bdwgc", "mono_metadata_parse_method_signature_full", m_mono_metadata_parse_method_signature_full },
    { "mono-2.0-bdwgc", "mono_metadata_parse_mh", m_mono_metadata_parse_mh },
    { "mono-2.0-bdwgc", "mono_metadata_parse_mh_full", m_mono_metadata_parse_mh_full },
    { "mono-2.0-bdwgc", "mono_metadata_parse_param", m_mono_metadata_parse_param },
    { "mono-2.0-bdwgc", "mono_metadata_parse_signature", m_mono_metadata_parse_signature },
    { "mono-2.0-bdwgc", "mono_metadata_parse_type", m_mono_metadata_parse_type },
    { "mono-2.0-bdwgc", "mono_metadata_parse_typedef_or_ref", m_mono_metadata_parse_typedef_or_ref },
    { "mono-2.0-bdwgc", "mono_metadata_properties_from_typedef", m_mono_metadata_properties_from_typedef },
    { "mono-2.0-bdwgc", "mono_metadata_signature_alloc", m_mono_metadata_signature_alloc },
    { "mono-2.0-bdwgc", "mono_metadata_signature_dup", m_mono_metadata_signature_dup },
    { "mono-2.0-bdwgc", "mono_metadata_signature_equal", m_mono_metadata_signature_equal },
    { "mono-2.0-bdwgc", "mono_metadata_string_heap", m_mono_metadata_string_heap },
    { "mono-2.0-bdwgc", "mono_metadata_token_from_dor", m_mono_metadata_token_from_dor },
    { "mono-2.0-bdwgc", "mono_metadata_translate_token_index", m_mono_metadata_translate_token_index },
    { "mono-2.0-bdwgc", "mono_metadata_type_equal", m_mono_metadata_type_equal },
    { "mono-2.0-bdwgc", "mono_metadata_type_hash", m_mono_metadata_type_hash },
    { "mono-2.0-bdwgc", "mono_metadata_typedef_from_field", m_mono_metadata_typedef_from_field },
    { "mono-2.0-bdwgc", "mono_metadata_typedef_from_method", m_mono_metadata_typedef_from_method },
    { "mono-2.0-bdwgc", "mono_metadata_user_string", m_mono_metadata_user_string },
    { "mono-2.0-bdwgc", "mono_method_body_get_object", m_mono_method_body_get_object },
    { "mono-2.0-bdwgc", "mono_method_builder_ilgen_init", m_mono_method_builder_ilgen_init },
    { "mono-2.0-bdwgc", "mono_method_can_access_field", m_mono_method_can_access_field },
    { "mono-2.0-bdwgc", "mono_method_can_access_method", m_mono_method_can_access_method },
    { "mono-2.0-bdwgc", "mono_method_desc_free", m_mono_method_desc_free },
    { "mono-2.0-bdwgc", "mono_method_desc_from_method", m_mono_method_desc_from_method },
    { "mono-2.0-bdwgc", "mono_method_desc_full_match", m_mono_method_desc_full_match },
    { "mono-2.0-bdwgc", "mono_method_desc_is_full", m_mono_method_desc_is_full },
    { "mono-2.0-bdwgc", "mono_method_desc_match", m_mono_method_desc_match },
    { "mono-2.0-bdwgc", "mono_method_desc_new", m_mono_method_desc_new },
    { "mono-2.0-bdwgc", "mono_method_desc_search_in_class", m_mono_method_desc_search_in_class },
    { "mono-2.0-bdwgc", "mono_method_desc_search_in_image", m_mono_method_desc_search_in_image },
    { "mono-2.0-bdwgc", "mono_method_full_name", m_mono_method_full_name },
    { "mono-2.0-bdwgc", "mono_method_get_class", m_mono_method_get_class },
    { "mono-2.0-bdwgc", "mono_method_get_context", m_mono_method_get_context },
    { "mono-2.0-bdwgc", "mono_method_get_flags", m_mono_method_get_flags },
    { "mono-2.0-bdwgc", "mono_method_get_full_name", m_mono_method_get_full_name },
    { "mono-2.0-bdwgc", "mono_method_get_generic_container", m_mono_method_get_generic_container },
    { "mono-2.0-bdwgc", "mono_method_get_header", m_mono_method_get_header },
    { "mono-2.0-bdwgc", "mono_method_get_header_checked", m_mono_method_get_header_checked },
    { "mono-2.0-bdwgc", "mono_method_get_index", m_mono_method_get_index },
    { "mono-2.0-bdwgc", "mono_method_get_last_managed", m_mono_method_get_last_managed },
    { "mono-2.0-bdwgc", "mono_method_get_marshal_info", m_mono_method_get_marshal_info },
    { "mono-2.0-bdwgc", "mono_method_get_name", m_mono_method_get_name },
    { "mono-2.0-bdwgc", "mono_method_get_object", m_mono_method_get_object },
    { "mono-2.0-bdwgc", "mono_method_get_param_names", m_mono_method_get_param_names },
    { "mono-2.0-bdwgc", "mono_method_get_param_token", m_mono_method_get_param_token },
    { "mono-2.0-bdwgc", "mono_method_get_reflection_name", m_mono_method_get_reflection_name },
    { "mono-2.0-bdwgc", "mono_method_get_signature", m_mono_method_get_signature },
    { "mono-2.0-bdwgc", "mono_method_get_signature_full", m_mono_method_get_signature_full },
    { "mono-2.0-bdwgc", "mono_method_get_token", m_mono_method_get_token },
    { "mono-2.0-bdwgc", "mono_method_get_unmanaged_thunk", m_mono_method_get_unmanaged_thunk },
    { "mono-2.0-bdwgc", "mono_method_has_marshal_info", m_mono_method_has_marshal_info },
    { "mono-2.0-bdwgc", "mono_method_header_get_clauses", m_mono_method_header_get_clauses },
    { "mono-2.0-bdwgc", "mono_method_header_get_code", m_mono_method_header_get_code },
    { "mono-2.0-bdwgc", "mono_method_header_get_locals", m_mono_method_header_get_locals },
    { "mono-2.0-bdwgc", "mono_method_header_get_num_clauses", m_mono_method_header_get_num_clauses },
    { "mono-2.0-bdwgc", "mono_method_print_code", m_mono_method_print_code },
    { "mono-2.0-bdwgc", "mono_method_signature", m_mono_method_signature },
    { "mono-2.0-bdwgc", "mono_method_signature_checked_slow", m_mono_method_signature_checked_slow },
    { "mono-2.0-bdwgc", "mono_method_signature_internal_slow", m_mono_method_signature_internal_slow },
    { "mono-2.0-bdwgc", "mono_method_verify", m_mono_method_verify },
    { "mono-2.0-bdwgc", "mono_mlist_alloc", m_mono_mlist_alloc },
    { "mono-2.0-bdwgc", "mono_mlist_append", m_mono_mlist_append },
    { "mono-2.0-bdwgc", "mono_mlist_get_data", m_mono_mlist_get_data },
    { "mono-2.0-bdwgc", "mono_mlist_last", m_mono_mlist_last },
    { "mono-2.0-bdwgc", "mono_mlist_length", m_mono_mlist_length },
    { "mono-2.0-bdwgc", "mono_mlist_next", m_mono_mlist_next },
    { "mono-2.0-bdwgc", "mono_mlist_prepend", m_mono_mlist_prepend },
    { "mono-2.0-bdwgc", "mono_mlist_remove_item", m_mono_mlist_remove_item },
    { "mono-2.0-bdwgc", "mono_mlist_set_data", m_mono_mlist_set_data },
    { "mono-2.0-bdwgc", "mono_mlist_set_next", m_mono_mlist_set_next },
    { "mono-2.0-bdwgc", "mono_module_file_get_object", m_mono_module_file_get_object },
    { "mono-2.0-bdwgc", "mono_module_get_object", m_mono_module_get_object },
    { "mono-2.0-bdwgc", "mono_monitor_enter", m_mono_monitor_enter },
    { "mono-2.0-bdwgc", "mono_monitor_enter_v4", m_mono_monitor_enter_v4 },
    { "mono-2.0-bdwgc", "mono_monitor_exit", m_mono_monitor_exit },
    { "mono-2.0-bdwgc", "mono_monitor_try_enter", m_mono_monitor_try_enter },
    { "mono-2.0-bdwgc", "mono_mprotect", m_mono_mprotect },
    { "mono-2.0-bdwgc", "mono_native_getrootdir", m_mono_native_getrootdir },
    { "mono-2.0-bdwgc", "mono_native_thread_create", m_mono_native_thread_create },
    { "mono-2.0-bdwgc", "mono_native_thread_id_equals", m_mono_native_thread_id_equals },
    { "mono-2.0-bdwgc", "mono_native_thread_id_get", m_mono_native_thread_id_get },
    { "mono-2.0-bdwgc", "mono_native_thread_join", m_mono_native_thread_join },
    { "mono-2.0-bdwgc", "mono_native_thread_set_name", m_mono_native_thread_set_name },
    { "mono-2.0-bdwgc", "mono_object_castclass_mbyref", m_mono_object_castclass_mbyref },
    { "mono-2.0-bdwgc", "mono_object_clone", m_mono_object_clone },
    { "mono-2.0-bdwgc", "mono_object_describe", m_mono_object_describe },
    { "mono-2.0-bdwgc", "mono_object_describe_fields", m_mono_object_describe_fields },
    { "mono-2.0-bdwgc", "mono_object_get_class", m_mono_object_get_class },
    { "mono-2.0-bdwgc", "mono_object_get_domain", m_mono_object_get_domain },
    { "mono-2.0-bdwgc", "mono_object_get_size", m_mono_object_get_size },
    { "mono-2.0-bdwgc", "mono_object_get_size_internal", m_mono_object_get_size_internal },
    { "mono-2.0-bdwgc", "mono_object_get_virtual_method", m_mono_object_get_virtual_method },
    { "mono-2.0-bdwgc", "mono_object_get_vtable", m_mono_object_get_vtable },
    { "mono-2.0-bdwgc", "mono_object_get_vtable_internal", m_mono_object_get_vtable_internal },
    { "mono-2.0-bdwgc", "mono_object_hash", m_mono_object_hash },
    { "mono-2.0-bdwgc", "mono_object_isinst", m_mono_object_isinst },
    { "mono-2.0-bdwgc", "mono_object_isinst_mbyref", m_mono_object_isinst_mbyref },
    { "mono-2.0-bdwgc", "mono_object_new", m_mono_object_new },
    { "mono-2.0-bdwgc", "mono_object_new_alloc_specific", m_mono_object_new_alloc_specific },
    { "mono-2.0-bdwgc", "mono_object_new_fast", m_mono_object_new_fast },
    { "mono-2.0-bdwgc", "mono_object_new_from_token", m_mono_object_new_from_token },
    { "mono-2.0-bdwgc", "mono_object_new_specific", m_mono_object_new_specific },
    { "mono-2.0-bdwgc", "mono_object_to_string", m_mono_object_to_string },
    { "mono-2.0-bdwgc", "mono_object_unbox", m_mono_object_unbox },
    { "mono-2.0-bdwgc", "mono_opcode_name", m_mono_opcode_name },
    { "mono-2.0-bdwgc", "mono_opcode_value", m_mono_opcode_value },
    { "mono-2.0-bdwgc", "mono_os_event_destroy", m_mono_os_event_destroy },
    { "mono-2.0-bdwgc", "mono_os_event_init", m_mono_os_event_init },
    { "mono-2.0-bdwgc", "mono_os_event_reset", m_mono_os_event_reset },
    { "mono-2.0-bdwgc", "mono_os_event_set", m_mono_os_event_set },
    { "mono-2.0-bdwgc", "mono_os_event_wait_multiple", m_mono_os_event_wait_multiple },
    { "mono-2.0-bdwgc", "mono_os_event_wait_one", m_mono_os_event_wait_one },
    { "mono-2.0-bdwgc", "mono_pagesize", m_mono_pagesize },
    { "mono-2.0-bdwgc", "mono_param_get_objects", m_mono_param_get_objects },
    { "mono-2.0-bdwgc", "mono_parse_default_optimizations", m_mono_parse_default_optimizations },
    { "mono-2.0-bdwgc", "mono_parse_env_options", m_mono_parse_env_options },
    { "mono-2.0-bdwgc", "mono_parse_options_from", m_mono_parse_options_from },
    { "mono-2.0-bdwgc", "mono_path_canonicalize", m_mono_path_canonicalize },
    { "mono-2.0-bdwgc", "mono_path_resolve_symlinks", m_mono_path_resolve_symlinks },
    { "mono-2.0-bdwgc", "mono_pe_file_open", m_mono_pe_file_open },
    { "mono-2.0-bdwgc", "mono_perfcounter_foreach", m_mono_perfcounter_foreach },
    { "mono-2.0-bdwgc", "mono_perfcounters_init", m_mono_perfcounters_init },
    { "mono-2.0-bdwgc", "mono_personality", m_mono_personality },
    { "mono-2.0-bdwgc", "mono_pmip", m_mono_pmip },
    { "mono-2.0-bdwgc", "mono_poll", m_mono_poll },
    { "mono-2.0-bdwgc", "mono_ppdb_get_signature", m_mono_ppdb_get_signature },
    { "mono-2.0-bdwgc", "mono_print_method_from_ip", m_mono_print_method_from_ip },
    { "mono-2.0-bdwgc", "mono_print_thread_dump", m_mono_print_thread_dump },
    { "mono-2.0-bdwgc", "mono_print_thread_dump_from_ctx", m_mono_print_thread_dump_from_ctx },
    { "mono-2.0-bdwgc", "mono_print_unhandled_exception", m_mono_print_unhandled_exception },
    { "mono-2.0-bdwgc", "mono_profiler_call_context_free_buffer", m_mono_profiler_call_context_free_buffer },
    { "mono-2.0-bdwgc", "mono_profiler_call_context_get_argument", m_mono_profiler_call_context_get_argument },
    { "mono-2.0-bdwgc", "mono_profiler_call_context_get_local", m_mono_profiler_call_context_get_local },
    { "mono-2.0-bdwgc", "mono_profiler_call_context_get_result", m_mono_profiler_call_context_get_result },
    { "mono-2.0-bdwgc", "mono_profiler_call_context_get_this", m_mono_profiler_call_context_get_this },
    { "mono-2.0-bdwgc", "mono_profiler_create", m_mono_profiler_create },
    { "mono-2.0-bdwgc", "mono_profiler_enable_allocations", m_mono_profiler_enable_allocations },
    { "mono-2.0-bdwgc", "mono_profiler_enable_call_context_introspection", m_mono_profiler_enable_call_context_introspection },
    { "mono-2.0-bdwgc", "mono_profiler_enable_clauses", m_mono_profiler_enable_clauses },
    { "mono-2.0-bdwgc", "mono_profiler_enable_coverage", m_mono_profiler_enable_coverage },
    { "mono-2.0-bdwgc", "mono_profiler_enable_sampling", m_mono_profiler_enable_sampling },
    { "mono-2.0-bdwgc", "mono_profiler_get_all_coverage_data", m_mono_profiler_get_all_coverage_data },
    { "mono-2.0-bdwgc", "mono_profiler_get_coverage_data", m_mono_profiler_get_coverage_data },
    { "mono-2.0-bdwgc", "mono_profiler_get_sample_mode", m_mono_profiler_get_sample_mode },
    { "mono-2.0-bdwgc", "mono_profiler_install", m_mono_profiler_install },
    { "mono-2.0-bdwgc", "mono_profiler_install_allocation", m_mono_profiler_install_allocation },
    { "mono-2.0-bdwgc", "mono_profiler_install_enter_leave", m_mono_profiler_install_enter_leave },
    { "mono-2.0-bdwgc", "mono_profiler_install_exception", m_mono_profiler_install_exception },
    { "mono-2.0-bdwgc", "mono_profiler_install_gc", m_mono_profiler_install_gc },
    { "mono-2.0-bdwgc", "mono_profiler_install_jit_end", m_mono_profiler_install_jit_end },
    { "mono-2.0-bdwgc", "mono_profiler_install_thread", m_mono_profiler_install_thread },
    { "mono-2.0-bdwgc", "mono_profiler_load", m_mono_profiler_load },
    { "mono-2.0-bdwgc", "mono_profiler_reset_all_coverage", m_mono_profiler_reset_all_coverage },
    { "mono-2.0-bdwgc", "mono_profiler_reset_coverage", m_mono_profiler_reset_coverage },
    { "mono-2.0-bdwgc", "mono_profiler_set_call_instrumentation_filter_callback", m_mono_profiler_set_call_instrumentation_filter_callback },
    { "mono-2.0-bdwgc", "mono_profiler_set_cleanup_callback", m_mono_profiler_set_cleanup_callback },
    { "mono-2.0-bdwgc", "mono_profiler_set_coverage_filter_callback", m_mono_profiler_set_coverage_filter_callback },
    { "mono-2.0-bdwgc", "mono_profiler_set_events", m_mono_profiler_set_events },
    { "mono-2.0-bdwgc", "mono_profiler_set_sample_mode", m_mono_profiler_set_sample_mode },
    { "mono-2.0-bdwgc", "mono_property_get_flags", m_mono_property_get_flags },
    { "mono-2.0-bdwgc", "mono_property_get_get_method", m_mono_property_get_get_method },
    { "mono-2.0-bdwgc", "mono_property_get_name", m_mono_property_get_name },
    { "mono-2.0-bdwgc", "mono_property_get_object", m_mono_property_get_object },
    { "mono-2.0-bdwgc", "mono_property_get_parent", m_mono_property_get_parent },
    { "mono-2.0-bdwgc", "mono_property_get_set_method", m_mono_property_get_set_method },
    { "mono-2.0-bdwgc", "mono_property_get_value", m_mono_property_get_value },
    { "mono-2.0-bdwgc", "mono_property_hash_destroy", m_mono_property_hash_destroy },
    { "mono-2.0-bdwgc", "mono_property_hash_insert", m_mono_property_hash_insert },
    { "mono-2.0-bdwgc", "mono_property_hash_lookup", m_mono_property_hash_lookup },
    { "mono-2.0-bdwgc", "mono_property_hash_new", m_mono_property_hash_new },
    { "mono-2.0-bdwgc", "mono_property_hash_remove_object", m_mono_property_hash_remove_object },
    { "mono-2.0-bdwgc", "mono_property_set_value", m_mono_property_set_value },
    { "mono-2.0-bdwgc", "mono_ptr_class_get", m_mono_ptr_class_get },
    { "mono-2.0-bdwgc", "mono_raise_exception", m_mono_raise_exception },
    { "mono-2.0-bdwgc", "mono_reflection_assembly_get_assembly", m_mono_reflection_assembly_get_assembly },
    { "mono-2.0-bdwgc", "mono_reflection_free_type_info", m_mono_reflection_free_type_info },
    { "mono-2.0-bdwgc", "mono_reflection_get_custom_attrs", m_mono_reflection_get_custom_attrs },
    { "mono-2.0-bdwgc", "mono_reflection_get_custom_attrs_blob", m_mono_reflection_get_custom_attrs_blob },
    { "mono-2.0-bdwgc", "mono_reflection_get_custom_attrs_by_type", m_mono_reflection_get_custom_attrs_by_type },
    { "mono-2.0-bdwgc", "mono_reflection_get_custom_attrs_data", m_mono_reflection_get_custom_attrs_data },
    { "mono-2.0-bdwgc", "mono_reflection_get_custom_attrs_info", m_mono_reflection_get_custom_attrs_info },
    { "mono-2.0-bdwgc", "mono_reflection_get_token", m_mono_reflection_get_token },
    { "mono-2.0-bdwgc", "mono_reflection_get_type", m_mono_reflection_get_type },
    { "mono-2.0-bdwgc", "mono_reflection_parse_type", m_mono_reflection_parse_type },
    { "mono-2.0-bdwgc", "mono_reflection_type_from_name", m_mono_reflection_type_from_name },
    { "mono-2.0-bdwgc", "mono_reflection_type_get_type", m_mono_reflection_type_get_type },
    { "mono-2.0-bdwgc", "mono_register_bundled_assemblies", m_mono_register_bundled_assemblies },
    { "mono-2.0-bdwgc", "mono_register_bundled_satellite_assemblies", m_mono_register_bundled_satellite_assemblies },
    { "mono-2.0-bdwgc", "mono_register_config_for_assembly", m_mono_register_config_for_assembly },
    { "mono-2.0-bdwgc", "mono_register_machine_config", m_mono_register_machine_config },
    { "mono-2.0-bdwgc", "mono_register_symfile_for_assembly", m_mono_register_symfile_for_assembly },
    { "mono-2.0-bdwgc", "mono_regression_test_step", m_mono_regression_test_step },
    { "mono-2.0-bdwgc", "mono_reraise_exception", m_mono_reraise_exception },
    { "mono-2.0-bdwgc", "mono_runtime_class_init", m_mono_runtime_class_init },
    { "mono-2.0-bdwgc", "mono_runtime_cleanup", m_mono_runtime_cleanup },
    { "mono-2.0-bdwgc", "mono_runtime_delegate_invoke", m_mono_runtime_delegate_invoke },
    { "mono-2.0-bdwgc", "mono_runtime_exec_main", m_mono_runtime_exec_main },
    { "mono-2.0-bdwgc", "mono_runtime_exec_managed_code", m_mono_runtime_exec_managed_code },
    { "mono-2.0-bdwgc", "mono_runtime_get_aotid", m_mono_runtime_get_aotid },
    { "mono-2.0-bdwgc", "mono_runtime_get_main_args", m_mono_runtime_get_main_args },
    { "mono-2.0-bdwgc", "mono_runtime_init", m_mono_runtime_init },
    { "mono-2.0-bdwgc", "mono_runtime_invoke", m_mono_runtime_invoke },
    { "mono-2.0-bdwgc", "mono_runtime_invoke_array", m_mono_runtime_invoke_array },
    { "mono-2.0-bdwgc", "mono_runtime_is_shutting_down", m_mono_runtime_is_shutting_down },
    { "mono-2.0-bdwgc", "mono_runtime_object_init", m_mono_runtime_object_init },
    { "mono-2.0-bdwgc", "mono_runtime_quit", m_mono_runtime_quit },
    { "mono-2.0-bdwgc", "mono_runtime_resource_check_limit", m_mono_runtime_resource_check_limit },
    { "mono-2.0-bdwgc", "mono_runtime_resource_limit", m_mono_runtime_resource_limit },
    { "mono-2.0-bdwgc", "mono_runtime_resource_set_callback", m_mono_runtime_resource_set_callback },
    { "mono-2.0-bdwgc", "mono_runtime_run_main", m_mono_runtime_run_main },
    { "mono-2.0-bdwgc", "mono_runtime_set_main_args", m_mono_runtime_set_main_args },
    { "mono-2.0-bdwgc", "mono_runtime_set_pending_exception", m_mono_runtime_set_pending_exception },
    { "mono-2.0-bdwgc", "mono_runtime_set_shutting_down", m_mono_runtime_set_shutting_down },
    { "mono-2.0-bdwgc", "mono_runtime_try_invoke", m_mono_runtime_try_invoke },
    { "mono-2.0-bdwgc", "mono_runtime_unhandled_exception_policy_set", m_mono_runtime_unhandled_exception_policy_set },
    { "mono-2.0-bdwgc", "mono_security_core_clr_get_options", m_mono_security_core_clr_get_options },
    { "mono-2.0-bdwgc", "mono_security_core_clr_require_elevated_permissions", m_mono_security_core_clr_require_elevated_permissions },
    { "mono-2.0-bdwgc", "mono_security_core_clr_set_options", m_mono_security_core_clr_set_options },
    { "mono-2.0-bdwgc", "mono_security_enable_core_clr", m_mono_security_enable_core_clr },
    { "mono-2.0-bdwgc", "mono_security_set_core_clr_platform_callback", m_mono_security_set_core_clr_platform_callback },
    { "mono-2.0-bdwgc", "mono_security_set_mode", m_mono_security_set_mode },
    { "mono-2.0-bdwgc", "mono_set_allocator_vtable", m_mono_set_allocator_vtable },
    { "mono-2.0-bdwgc", "mono_set_assemblies_path", m_mono_set_assemblies_path },
    { "mono-2.0-bdwgc", "mono_set_assemblies_path_null_separated", m_mono_set_assemblies_path_null_separated },
    { "mono-2.0-bdwgc", "mono_set_break_policy", m_mono_set_break_policy },
    { "mono-2.0-bdwgc", "mono_set_config_dir", m_mono_set_config_dir },
    { "mono-2.0-bdwgc", "mono_set_crash_chaining", m_mono_set_crash_chaining },
    { "mono-2.0-bdwgc", "mono_set_defaults", m_mono_set_defaults },
    { "mono-2.0-bdwgc", "mono_set_dirs", m_mono_set_dirs },
    { "mono-2.0-bdwgc", "mono_set_find_plugin_callback", m_mono_set_find_plugin_callback },
    { "mono-2.0-bdwgc", "mono_set_ignore_version_and_key_when_finding_assemblies_already_loaded", m_mono_set_ignore_version_and_key_when_finding_assemblies_already_loaded },
    { "mono-2.0-bdwgc", "mono_set_is_debugger_attached", m_mono_set_is_debugger_attached },
    { "mono-2.0-bdwgc", "mono_set_rootdir", m_mono_set_rootdir },
    { "mono-2.0-bdwgc", "mono_set_signal_chaining", m_mono_set_signal_chaining },
    { "mono-2.0-bdwgc", "mono_set_use_llvm", m_mono_set_use_llvm },
    { "mono-2.0-bdwgc", "mono_setmmapjit", m_mono_setmmapjit },
    { "mono-2.0-bdwgc", "mono_sha1_final", m_mono_sha1_final },
    { "mono-2.0-bdwgc", "mono_sha1_get_digest", m_mono_sha1_get_digest },
    { "mono-2.0-bdwgc", "mono_sha1_get_digest_from_file", m_mono_sha1_get_digest_from_file },
    { "mono-2.0-bdwgc", "mono_sha1_init", m_mono_sha1_init },
    { "mono-2.0-bdwgc", "mono_sha1_update", m_mono_sha1_update },
    { "mono-2.0-bdwgc", "mono_shared_area", m_mono_shared_area },
    { "mono-2.0-bdwgc", "mono_shared_area_for_pid", m_mono_shared_area_for_pid },
    { "mono-2.0-bdwgc", "mono_shared_area_instances", m_mono_shared_area_instances },
    { "mono-2.0-bdwgc", "mono_shared_area_remove", m_mono_shared_area_remove },
    { "mono-2.0-bdwgc", "mono_shared_area_unload", m_mono_shared_area_unload },
    { "mono-2.0-bdwgc", "mono_signature_explicit_this", m_mono_signature_explicit_this },
    { "mono-2.0-bdwgc", "mono_signature_full_name", m_mono_signature_full_name },
    { "mono-2.0-bdwgc", "mono_signature_get_call_conv", m_mono_signature_get_call_conv },
    { "mono-2.0-bdwgc", "mono_signature_get_desc", m_mono_signature_get_desc },
    { "mono-2.0-bdwgc", "mono_signature_get_param_count", m_mono_signature_get_param_count },
    { "mono-2.0-bdwgc", "mono_signature_get_params", m_mono_signature_get_params },
    { "mono-2.0-bdwgc", "mono_signature_get_return_type", m_mono_signature_get_return_type },
    { "mono-2.0-bdwgc", "mono_signature_hash", m_mono_signature_hash },
    { "mono-2.0-bdwgc", "mono_signature_is_instance", m_mono_signature_is_instance },
    { "mono-2.0-bdwgc", "mono_signature_param_is_out", m_mono_signature_param_is_out },
    { "mono-2.0-bdwgc", "mono_signature_vararg_start", m_mono_signature_vararg_start },
    { "mono-2.0-bdwgc", "mono_stack_walk", m_mono_stack_walk },
    { "mono-2.0-bdwgc", "mono_stack_walk_async_safe", m_mono_stack_walk_async_safe },
    { "mono-2.0-bdwgc", "mono_stack_walk_no_il", m_mono_stack_walk_no_il },
    { "mono-2.0-bdwgc", "mono_store_remote_field", m_mono_store_remote_field },
    { "mono-2.0-bdwgc", "mono_store_remote_field_new", m_mono_store_remote_field_new },
    { "mono-2.0-bdwgc", "mono_string_chars", m_mono_string_chars },
    { "mono-2.0-bdwgc", "mono_string_empty", m_mono_string_empty },
    { "mono-2.0-bdwgc", "mono_string_empty_wrapper", m_mono_string_empty_wrapper },
    { "mono-2.0-bdwgc", "mono_string_equal", m_mono_string_equal },
    { "mono-2.0-bdwgc", "mono_string_from_bstr", m_mono_string_from_bstr },
    { "mono-2.0-bdwgc", "mono_string_from_utf16", m_mono_string_from_utf16 },
    { "mono-2.0-bdwgc", "mono_string_from_utf32", m_mono_string_from_utf32 },
    { "mono-2.0-bdwgc", "mono_string_hash", m_mono_string_hash },
    { "mono-2.0-bdwgc", "mono_string_intern", m_mono_string_intern },
    { "mono-2.0-bdwgc", "mono_string_is_interned", m_mono_string_is_interned },
    { "mono-2.0-bdwgc", "mono_string_length", m_mono_string_length },
    { "mono-2.0-bdwgc", "mono_string_new", m_mono_string_new },
    { "mono-2.0-bdwgc", "mono_string_new_checked", m_mono_string_new_checked },
    { "mono-2.0-bdwgc", "mono_string_new_len", m_mono_string_new_len },
    { "mono-2.0-bdwgc", "mono_string_new_size", m_mono_string_new_size },
    { "mono-2.0-bdwgc", "mono_string_new_utf16", m_mono_string_new_utf16 },
    { "mono-2.0-bdwgc", "mono_string_new_utf32", m_mono_string_new_utf32 },
    { "mono-2.0-bdwgc", "mono_string_new_wrapper", m_mono_string_new_wrapper },
    { "mono-2.0-bdwgc", "mono_string_to_utf16", m_mono_string_to_utf16 },
    { "mono-2.0-bdwgc", "mono_string_to_utf32", m_mono_string_to_utf32 },
    { "mono-2.0-bdwgc", "mono_string_to_utf8", m_mono_string_to_utf8 },
    { "mono-2.0-bdwgc", "mono_string_to_utf8_checked", m_mono_string_to_utf8_checked },
    { "mono-2.0-bdwgc", "mono_stringify_assembly_name", m_mono_stringify_assembly_name },
    { "mono-2.0-bdwgc", "mono_table_info_get_rows", m_mono_table_info_get_rows },
    { "mono-2.0-bdwgc", "mono_thread_attach", m_mono_thread_attach },
    { "mono-2.0-bdwgc", "mono_thread_cleanup", m_mono_thread_cleanup },
    { "mono-2.0-bdwgc", "mono_thread_create", m_mono_thread_create },
    { "mono-2.0-bdwgc", "mono_thread_current", m_mono_thread_current },
    { "mono-2.0-bdwgc", "mono_thread_detach", m_mono_thread_detach },
    { "mono-2.0-bdwgc", "mono_thread_detach_if_exiting", m_mono_thread_detach_if_exiting },
    { "mono-2.0-bdwgc", "mono_thread_exit", m_mono_thread_exit },
    { "mono-2.0-bdwgc", "mono_thread_get_coop_aware", m_mono_thread_get_coop_aware },
    { "mono-2.0-bdwgc", "mono_thread_get_main", m_mono_thread_get_main },
    { "mono-2.0-bdwgc", "mono_thread_get_managed_id", m_mono_thread_get_managed_id },
    { "mono-2.0-bdwgc", "mono_thread_get_name_utf8", m_mono_thread_get_name_utf8 },
    { "mono-2.0-bdwgc", "mono_thread_get_undeniable_exception", m_mono_thread_get_undeniable_exception },
    { "mono-2.0-bdwgc", "mono_thread_has_sufficient_execution_stack", m_mono_thread_has_sufficient_execution_stack },
    { "mono-2.0-bdwgc", "mono_thread_hazardous_queue_free", m_mono_thread_hazardous_queue_free },
    { "mono-2.0-bdwgc", "mono_thread_hazardous_try_free", m_mono_thread_hazardous_try_free },
    { "mono-2.0-bdwgc", "mono_thread_hazardous_try_free_all", m_mono_thread_hazardous_try_free_all },
    { "mono-2.0-bdwgc", "mono_thread_info_attach", m_mono_thread_info_attach },
    { "mono-2.0-bdwgc", "mono_thread_info_current_unchecked", m_mono_thread_info_current_unchecked },
    { "mono-2.0-bdwgc", "mono_thread_info_detach", m_mono_thread_info_detach },
    { "mono-2.0-bdwgc", "mono_thread_info_get_flags", m_mono_thread_info_get_flags },
    { "mono-2.0-bdwgc", "mono_thread_info_get_small_id", m_mono_thread_info_get_small_id },
    { "mono-2.0-bdwgc", "mono_thread_info_get_tools_data", m_mono_thread_info_get_tools_data },
    { "mono-2.0-bdwgc", "mono_thread_info_install_interrupt", m_mono_thread_info_install_interrupt },
    { "mono-2.0-bdwgc", "mono_thread_info_register_small_id", m_mono_thread_info_register_small_id },
    { "mono-2.0-bdwgc", "mono_thread_info_set_flags", m_mono_thread_info_set_flags },
    { "mono-2.0-bdwgc", "mono_thread_info_set_tools_data", m_mono_thread_info_set_tools_data },
    { "mono-2.0-bdwgc", "mono_thread_info_uninstall_interrupt", m_mono_thread_info_uninstall_interrupt },
    { "mono-2.0-bdwgc", "mono_thread_info_yield", m_mono_thread_info_yield },
    { "mono-2.0-bdwgc", "mono_thread_init", m_mono_thread_init },
    { "mono-2.0-bdwgc", "mono_thread_internal_attach", m_mono_thread_internal_attach },
    { "mono-2.0-bdwgc", "mono_thread_internal_current", m_mono_thread_internal_current },
    { "mono-2.0-bdwgc", "mono_thread_internal_detach", m_mono_thread_internal_detach },
    { "mono-2.0-bdwgc", "mono_thread_is_foreign", m_mono_thread_is_foreign },
    { "mono-2.0-bdwgc", "mono_thread_manage", m_mono_thread_manage },
    { "mono-2.0-bdwgc", "mono_thread_new_init", m_mono_thread_new_init },
    { "mono-2.0-bdwgc", "mono_thread_pool_cleanup", m_mono_thread_pool_cleanup },
    { "mono-2.0-bdwgc", "mono_thread_pop_appdomain_ref", m_mono_thread_pop_appdomain_ref },
    { "mono-2.0-bdwgc", "mono_thread_push_appdomain_ref", m_mono_thread_push_appdomain_ref },
    { "mono-2.0-bdwgc", "mono_thread_set_coop_aware", m_mono_thread_set_coop_aware },
    { "mono-2.0-bdwgc", "mono_thread_set_main", m_mono_thread_set_main },
    { "mono-2.0-bdwgc", "mono_thread_set_manage_callback", m_mono_thread_set_manage_callback },
    { "mono-2.0-bdwgc", "mono_thread_set_name", m_mono_thread_set_name },
    { "mono-2.0-bdwgc", "mono_thread_stop", m_mono_thread_stop },
    { "mono-2.0-bdwgc", "mono_thread_suspend_all_other_threads", m_mono_thread_suspend_all_other_threads },
    { "mono-2.0-bdwgc", "mono_threads_assert_gc_safe_region", m_mono_threads_assert_gc_safe_region },
    { "mono-2.0-bdwgc", "mono_threads_assert_gc_unsafe_region", m_mono_threads_assert_gc_unsafe_region },
    { "mono-2.0-bdwgc", "mono_threads_attach_coop", m_mono_threads_attach_coop },
    { "mono-2.0-bdwgc", "mono_threads_attach_tools_thread", m_mono_threads_attach_tools_thread },
    { "mono-2.0-bdwgc", "mono_threads_detach_coop", m_mono_threads_detach_coop },
    { "mono-2.0-bdwgc", "mono_threads_enter_gc_safe_region", m_mono_threads_enter_gc_safe_region },
    { "mono-2.0-bdwgc", "mono_threads_enter_gc_safe_region_internal", m_mono_threads_enter_gc_safe_region_internal },
    { "mono-2.0-bdwgc", "mono_threads_enter_gc_safe_region_unbalanced", m_mono_threads_enter_gc_safe_region_unbalanced },
    { "mono-2.0-bdwgc", "mono_threads_enter_gc_safe_region_with_info", m_mono_threads_enter_gc_safe_region_with_info },
    { "mono-2.0-bdwgc", "mono_threads_enter_gc_unsafe_region", m_mono_threads_enter_gc_unsafe_region },
    { "mono-2.0-bdwgc", "mono_threads_enter_gc_unsafe_region_unbalanced", m_mono_threads_enter_gc_unsafe_region_unbalanced },
    { "mono-2.0-bdwgc", "mono_threads_enter_gc_unsafe_region_with_info", m_mono_threads_enter_gc_unsafe_region_with_info },
    { "mono-2.0-bdwgc", "mono_threads_exit_gc_safe_region", m_mono_threads_exit_gc_safe_region },
    { "mono-2.0-bdwgc", "mono_threads_exit_gc_safe_region_internal", m_mono_threads_exit_gc_safe_region_internal },
    { "mono-2.0-bdwgc", "mono_threads_exit_gc_safe_region_unbalanced", m_mono_threads_exit_gc_safe_region_unbalanced },
    { "mono-2.0-bdwgc", "mono_threads_exit_gc_unsafe_region", m_mono_threads_exit_gc_unsafe_region },
    { "mono-2.0-bdwgc", "mono_threads_exit_gc_unsafe_region_internal", m_mono_threads_exit_gc_unsafe_region_internal },
    { "mono-2.0-bdwgc", "mono_threads_exit_gc_unsafe_region_unbalanced", m_mono_threads_exit_gc_unsafe_region_unbalanced },
    { "mono-2.0-bdwgc", "mono_threads_get_default_stacksize", m_mono_threads_get_default_stacksize },
    { "mono-2.0-bdwgc", "mono_threads_request_thread_dump", m_mono_threads_request_thread_dump },
    { "mono-2.0-bdwgc", "mono_threads_set_default_stacksize", m_mono_threads_set_default_stacksize },
    { "mono-2.0-bdwgc", "mono_threads_set_shutting_down", m_mono_threads_set_shutting_down },
    { "mono-2.0-bdwgc", "mono_trace_init", m_mono_trace_init },
    { "mono-2.0-bdwgc", "mono_trace_set_level_string", m_mono_trace_set_level_string },
    { "mono-2.0-bdwgc", "mono_trace_set_log_handler", m_mono_trace_set_log_handler },
    { "mono-2.0-bdwgc", "mono_trace_set_mask_string", m_mono_trace_set_mask_string },
    { "mono-2.0-bdwgc", "mono_trace_set_print_handler", m_mono_trace_set_print_handler },
    { "mono-2.0-bdwgc", "mono_trace_set_printerr_handler", m_mono_trace_set_printerr_handler },
    { "mono-2.0-bdwgc", "mono_tracev_inner", m_mono_tracev_inner },
    { "mono-2.0-bdwgc", "mono_type_create_from_typespec", m_mono_type_create_from_typespec },
    { "mono-2.0-bdwgc", "mono_type_full_name", m_mono_type_full_name },
    { "mono-2.0-bdwgc", "mono_type_generic_inst_is_valuetype", m_mono_type_generic_inst_is_valuetype },
    { "mono-2.0-bdwgc", "mono_type_get_array_type", m_mono_type_get_array_type },
    { "mono-2.0-bdwgc", "mono_type_get_attrs", m_mono_type_get_attrs },
    { "mono-2.0-bdwgc", "mono_type_get_class", m_mono_type_get_class },
    { "mono-2.0-bdwgc", "mono_type_get_desc", m_mono_type_get_desc },
    { "mono-2.0-bdwgc", "mono_type_get_modifiers", m_mono_type_get_modifiers },
    { "mono-2.0-bdwgc", "mono_type_get_name", m_mono_type_get_name },
    { "mono-2.0-bdwgc", "mono_type_get_name_full", m_mono_type_get_name_full },
    { "mono-2.0-bdwgc", "mono_type_get_object", m_mono_type_get_object },
    { "mono-2.0-bdwgc", "mono_type_get_ptr_type", m_mono_type_get_ptr_type },
    { "mono-2.0-bdwgc", "mono_type_get_signature", m_mono_type_get_signature },
    { "mono-2.0-bdwgc", "mono_type_get_type", m_mono_type_get_type },
    { "mono-2.0-bdwgc", "mono_type_get_underlying_type", m_mono_type_get_underlying_type },
    { "mono-2.0-bdwgc", "mono_type_is_byref", m_mono_type_is_byref },
    { "mono-2.0-bdwgc", "mono_type_is_generic_parameter", m_mono_type_is_generic_parameter },
    { "mono-2.0-bdwgc", "mono_type_is_pointer", m_mono_type_is_pointer },
    { "mono-2.0-bdwgc", "mono_type_is_primitive", m_mono_type_is_primitive },
    { "mono-2.0-bdwgc", "mono_type_is_reference", m_mono_type_is_reference },
    { "mono-2.0-bdwgc", "mono_type_is_struct", m_mono_type_is_struct },
    { "mono-2.0-bdwgc", "mono_type_is_valid_enum_basetype", m_mono_type_is_valid_enum_basetype },
    { "mono-2.0-bdwgc", "mono_type_is_void", m_mono_type_is_void },
    { "mono-2.0-bdwgc", "mono_type_size", m_mono_type_size },
    { "mono-2.0-bdwgc", "mono_type_stack_size", m_mono_type_stack_size },
    { "mono-2.0-bdwgc", "mono_type_to_unmanaged", m_mono_type_to_unmanaged },
    { "mono-2.0-bdwgc", "mono_unhandled_exception", m_mono_unhandled_exception },
    { "mono-2.0-bdwgc", "mono_unicode_from_external", m_mono_unicode_from_external },
    { "mono-2.0-bdwgc", "mono_unicode_to_external", m_mono_unicode_to_external },
    { "mono-2.0-bdwgc", "mono_unity_alloc", m_mono_unity_alloc },
    { "mono-2.0-bdwgc", "mono_unity_allocation_granularity", m_mono_unity_allocation_granularity },
    { "mono-2.0-bdwgc", "mono_unity_array_new_2d", m_mono_unity_array_new_2d },
    { "mono-2.0-bdwgc", "mono_unity_array_new_3d", m_mono_unity_array_new_3d },
    { "mono-2.0-bdwgc", "mono_unity_array_object_header_size", m_mono_unity_array_object_header_size },
    { "mono-2.0-bdwgc", "mono_unity_assembly_mempool_chunk_foreach", m_mono_unity_assembly_mempool_chunk_foreach },
    { "mono-2.0-bdwgc", "mono_unity_backtrace_from_context", m_mono_unity_backtrace_from_context },
    { "mono-2.0-bdwgc", "mono_unity_capture_memory_snapshot", m_mono_unity_capture_memory_snapshot },
    { "mono-2.0-bdwgc", "mono_unity_class_field_is_literal", m_mono_unity_class_field_is_literal },
    { "mono-2.0-bdwgc", "mono_unity_class_for_each", m_mono_unity_class_for_each },
    { "mono-2.0-bdwgc", "mono_unity_class_get", m_mono_unity_class_get },
    { "mono-2.0-bdwgc", "mono_unity_class_get_checked", m_mono_unity_class_get_checked },
    { "mono-2.0-bdwgc", "mono_unity_class_get_data_size", m_mono_unity_class_get_data_size },
    { "mono-2.0-bdwgc", "mono_unity_class_get_generic_argument_at", m_mono_unity_class_get_generic_argument_at },
    { "mono-2.0-bdwgc", "mono_unity_class_get_generic_argument_count", m_mono_unity_class_get_generic_argument_count },
    { "mono-2.0-bdwgc", "mono_unity_class_get_generic_parameter_at", m_mono_unity_class_get_generic_parameter_at },
    { "mono-2.0-bdwgc", "mono_unity_class_get_generic_parameter_count", m_mono_unity_class_get_generic_parameter_count },
    { "mono-2.0-bdwgc", "mono_unity_class_get_generic_type_definition", m_mono_unity_class_get_generic_type_definition },
    { "mono-2.0-bdwgc", "mono_unity_class_has_failure", m_mono_unity_class_has_failure },
    { "mono-2.0-bdwgc", "mono_unity_class_is_abstract", m_mono_unity_class_is_abstract },
    { "mono-2.0-bdwgc", "mono_unity_class_is_inited", m_mono_unity_class_is_inited },
    { "mono-2.0-bdwgc", "mono_unity_class_is_interface", m_mono_unity_class_is_interface },
    { "mono-2.0-bdwgc", "mono_unity_class_is_open_constructed_type", m_mono_unity_class_is_open_constructed_type },
    { "mono-2.0-bdwgc", "mono_unity_class_try_get_vtable", m_mono_unity_class_try_get_vtable },
    { "mono-2.0-bdwgc", "mono_unity_custom_attrs_construct", m_mono_unity_custom_attrs_construct },
    { "mono-2.0-bdwgc", "mono_unity_domain_mempool_chunk_foreach", m_mono_unity_domain_mempool_chunk_foreach },
    { "mono-2.0-bdwgc", "mono_unity_domain_set_config", m_mono_unity_domain_set_config },
    { "mono-2.0-bdwgc", "mono_unity_domain_unload", m_mono_unity_domain_unload },
    { "mono-2.0-bdwgc", "mono_unity_error_convert_to_exception", m_mono_unity_error_convert_to_exception },
    { "mono-2.0-bdwgc", "mono_unity_field_from_token_checked", m_mono_unity_field_from_token_checked },
    { "mono-2.0-bdwgc", "mono_unity_free_captured_memory_snapshot", m_mono_unity_free_captured_memory_snapshot },
    { "mono-2.0-bdwgc", "mono_unity_g_free", m_mono_unity_g_free },
    { "mono-2.0-bdwgc", "mono_unity_gc_disable", m_mono_unity_gc_disable },
    { "mono-2.0-bdwgc", "mono_unity_gc_enable", m_mono_unity_gc_enable },
    { "mono-2.0-bdwgc", "mono_unity_gc_handles_foreach_get_target", m_mono_unity_gc_handles_foreach_get_target },
    { "mono-2.0-bdwgc", "mono_unity_gc_heap_foreach", m_mono_unity_gc_heap_foreach },
    { "mono-2.0-bdwgc", "mono_unity_gc_is_disabled", m_mono_unity_gc_is_disabled },
    { "mono-2.0-bdwgc", "mono_unity_gc_set_mode", m_mono_unity_gc_set_mode },
    { "mono-2.0-bdwgc", "mono_unity_get_data_dir", m_mono_unity_get_data_dir },
    { "mono-2.0-bdwgc", "mono_unity_get_method_checked", m_mono_unity_get_method_checked },
    { "mono-2.0-bdwgc", "mono_unity_get_unitytls_interface", m_mono_unity_get_unitytls_interface },
    { "mono-2.0-bdwgc", "mono_unity_heap_validation_from_statics", m_mono_unity_heap_validation_from_statics },
    { "mono-2.0-bdwgc", "mono_unity_image_set_mempool_chunk_foreach", m_mono_unity_image_set_mempool_chunk_foreach },
    { "mono-2.0-bdwgc", "mono_unity_install_memory_callbacks", m_mono_unity_install_memory_callbacks },
    { "mono-2.0-bdwgc", "mono_unity_install_unitytls_interface", m_mono_unity_install_unitytls_interface },
    { "mono-2.0-bdwgc", "mono_unity_jit_cleanup", m_mono_unity_jit_cleanup },
    { "mono-2.0-bdwgc", "mono_unity_liveness_allocate_struct", m_mono_unity_liveness_allocate_struct },
    { "mono-2.0-bdwgc", "mono_unity_liveness_calculation_from_root", m_mono_unity_liveness_calculation_from_root },
    { "mono-2.0-bdwgc", "mono_unity_liveness_calculation_from_statics", m_mono_unity_liveness_calculation_from_statics },
    { "mono-2.0-bdwgc", "mono_unity_liveness_finalize", m_mono_unity_liveness_finalize },
    { "mono-2.0-bdwgc", "mono_unity_liveness_free_struct", m_mono_unity_liveness_free_struct },
    { "mono-2.0-bdwgc", "mono_unity_loader_get_last_error_and_error_prepare_exception", m_mono_unity_loader_get_last_error_and_error_prepare_exception },
    { "mono-2.0-bdwgc", "mono_unity_managed_callstack", m_mono_unity_managed_callstack },
    { "mono-2.0-bdwgc", "mono_unity_method_get_token", m_mono_unity_method_get_token },
    { "mono-2.0-bdwgc", "mono_unity_object_header_size", m_mono_unity_object_header_size },
    { "mono-2.0-bdwgc", "mono_unity_offset_of_array_bounds_in_array_object_header", m_mono_unity_offset_of_array_bounds_in_array_object_header },
    { "mono-2.0-bdwgc", "mono_unity_offset_of_array_length_in_array_object_header", m_mono_unity_offset_of_array_length_in_array_object_header },
    { "mono-2.0-bdwgc", "mono_unity_register_path_remapper", m_mono_unity_register_path_remapper },
    { "mono-2.0-bdwgc", "mono_unity_root_domain_mempool_chunk_foreach", m_mono_unity_root_domain_mempool_chunk_foreach },
    { "mono-2.0-bdwgc", "mono_unity_runtime_set_main_args", m_mono_unity_runtime_set_main_args },
    { "mono-2.0-bdwgc", "mono_unity_set_data_dir", m_mono_unity_set_data_dir },
    { "mono-2.0-bdwgc", "mono_unity_set_editor_logging_callback", m_mono_unity_set_editor_logging_callback },
    { "mono-2.0-bdwgc", "mono_unity_set_embeddinghostname", m_mono_unity_set_embeddinghostname },
    { "mono-2.0-bdwgc", "mono_unity_set_enable_handler_block_guards", m_mono_unity_set_enable_handler_block_guards },
    { "mono-2.0-bdwgc", "mono_unity_set_vprintf_func", m_mono_unity_set_vprintf_func },
    { "mono-2.0-bdwgc", "mono_unity_socket_security_enabled_set", m_mono_unity_socket_security_enabled_set },
    { "mono-2.0-bdwgc", "mono_unity_start_gc_world", m_mono_unity_start_gc_world },
    { "mono-2.0-bdwgc", "mono_unity_stop_gc_world", m_mono_unity_stop_gc_world },
    { "mono-2.0-bdwgc", "mono_unity_string_empty_wrapper", m_mono_unity_string_empty_wrapper },
    { "mono-2.0-bdwgc", "mono_unity_thread_fast_attach", m_mono_unity_thread_fast_attach },
    { "mono-2.0-bdwgc", "mono_unity_thread_fast_detach", m_mono_unity_thread_fast_detach },
    { "mono-2.0-bdwgc", "mono_unity_type_get_name_full_chunked", m_mono_unity_type_get_name_full_chunked },
    { "mono-2.0-bdwgc", "mono_unity_type_is_pointer_type", m_mono_unity_type_is_pointer_type },
    { "mono-2.0-bdwgc", "mono_unity_type_is_static", m_mono_unity_type_is_static },
    { "mono-2.0-bdwgc", "mono_unity_vtable_get_static_field_data", m_mono_unity_vtable_get_static_field_data },
    { "mono-2.0-bdwgc", "mono_upgrade_remote_class_wrapper", m_mono_upgrade_remote_class_wrapper },
    { "mono-2.0-bdwgc", "mono_utf8_from_external", m_mono_utf8_from_external },
    { "mono-2.0-bdwgc", "mono_utf8_validate_and_len", m_mono_utf8_validate_and_len },
    { "mono-2.0-bdwgc", "mono_utf8_validate_and_len_with_bounds", m_mono_utf8_validate_and_len_with_bounds },
    { "mono-2.0-bdwgc", "mono_validate_object_pointer", m_mono_validate_object_pointer },
    { "mono-2.0-bdwgc", "mono_validate_string_pointer", m_mono_validate_string_pointer },
    { "mono-2.0-bdwgc", "mono_valloc", m_mono_valloc },
    { "mono-2.0-bdwgc", "mono_valloc_aligned", m_mono_valloc_aligned },
    { "mono-2.0-bdwgc", "mono_valloc_granule", m_mono_valloc_granule },
    { "mono-2.0-bdwgc", "mono_value_box", m_mono_value_box },
    { "mono-2.0-bdwgc", "mono_value_copy", m_mono_value_copy },
    { "mono-2.0-bdwgc", "mono_value_copy_array", m_mono_value_copy_array },
    { "mono-2.0-bdwgc", "mono_value_describe_fields", m_mono_value_describe_fields },
    { "mono-2.0-bdwgc", "mono_verifier_set_mode", m_mono_verifier_set_mode },
    { "mono-2.0-bdwgc", "mono_verify_corlib", m_mono_verify_corlib },
    { "mono-2.0-bdwgc", "mono_vfree", m_mono_vfree },
    { "mono-2.0-bdwgc", "mono_vtable_class", m_mono_vtable_class },
    { "mono-2.0-bdwgc", "mono_vtable_class_internal", m_mono_vtable_class_internal },
    { "mono-2.0-bdwgc", "mono_vtable_domain", m_mono_vtable_domain },
    { "mono-2.0-bdwgc", "mono_vtable_domain_internal", m_mono_vtable_domain_internal },
    { "mono-2.0-bdwgc", "mono_vtable_get_static_field_data", m_mono_vtable_get_static_field_data },
    { "mono-2.0-bdwgc", "mono_win32_compat_CopyMemory", m_mono_win32_compat_CopyMemory },
    { "mono-2.0-bdwgc", "mono_win32_compat_FillMemory", m_mono_win32_compat_FillMemory },
    { "mono-2.0-bdwgc", "mono_win32_compat_MoveMemory", m_mono_win32_compat_MoveMemory },
    { "mono-2.0-bdwgc", "mono_win32_compat_ZeroMemory", m_mono_win32_compat_ZeroMemory },
    { "mono-2.0-bdwgc", "unity_mono_method_is_generic", m_unity_mono_method_is_generic },
    { "mono-2.0-bdwgc", "unity_mono_method_is_inflated", m_unity_mono_method_is_inflated },
    { "mono-2.0-bdwgc", "unity_mono_reflection_method_get_method", m_unity_mono_reflection_method_get_method },
    { "mono-2.0-bdwgc", "mono_gc_set_heap_validate_frequency", m_mono_gc_set_heap_validate_frequency },
    { "mono-2.0-bdwgc", "mono_gc_set_heap_verifier_callback", m_mono_gc_set_heap_verifier_callback },
    { "mono-2.0-bdwgc", "mono_unity_lock_dynamic_function_access_tables64", m_mono_unity_lock_dynamic_function_access_tables64 },
    { "mono-2.0-bdwgc", "mono_unity_unlock_dynamic_function_access_tables64", m_mono_unity_unlock_dynamic_function_access_tables64 },
};
const size_t y0_mono_nexports = 1129;
