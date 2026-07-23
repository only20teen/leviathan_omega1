#include "../include/leviathan.h"
#include "plan.h"
/* neural/main.c — lv_neural_init() dispatches every subdomain's smoke-test. */

/* forward decls */
void ni_bci(void);void ni_neuralink(void);void ni_emg(void);

/* core */
extern void lv_act_relu(float*,int);
extern void lv_init_he(float*,int,int);
extern void lv_dense_forward(const float*,const float*,const float*,float*,int,int);
extern void lv_opt_sgd(float*,const float*,float,int);
extern void lv_backprop_run(void*,int,const float*,float*);
extern void lv_mlp_forward(void*,int,const float*,float*);
extern void lv_conv2d_forward(const float*,const float*,const float*,float*,int,int,int,int,int);
extern void lv_rnn_forward(const void*,const float*,int,float*,float*);
extern void lv_lstm_forward(const void*,const float*,int,float*,float*,float*);
extern void lv_gru_forward(const void*,const float*,int,float*,float*);
extern void lv_transformer_self_attn(const float*,const float*,const float*,float*,int,int);
extern void lv_vae_reparam(const float*,const float*,float*,int);
extern void lv_gan_loss(const void*,const float*,const float*);
extern void lv_ddpm_forward(const void*,const float*,float*,int,int);
extern void lv_replay_init(void*,int);
extern void lv_checkpoint_save(const char*,void**,int*,int);

/* bci */
extern void lv_eeg_filter(const void*,const float*,float*,int);
extern void lv_csp_compute(const float*,const float*,int,float*);
extern void lv_mi_classify(const void*,const float*);
extern void lv_p300_score(const float*,int,int);
extern void lv_ssvep_classify(const float*,const float*,int);
extern void lv_neuralink_push_spike(void*);
extern void lv_sensory_inject_erp(void*,int,float);
extern void lv_intent_decode(const void*,const float*,int,float*);
extern void lv_affect_read(const float*,int,float,float*,float*);
extern void lv_bci_detect_adv(const float*,int,float);

/* adversarial */
extern void lv_fgsm_perturb(float*,const float*,int,float);
extern void lv_pgd_perturb(float*,const float*,const float*,int,float,float,int);
extern void lv_cw_loss(const float*,int,int);
extern void lv_deepfool_perturb(float*,const float*,const float*,int,int,int);
extern void lv_jsma_perturb(float*,const float*,int,int,int,float,int);
extern void lv_adv_patch_optimize(float*,const float*,float,int,int,float,int);
extern void lv_boundary_walk(float*,const float*,int,float,int(*)(float*,int));
extern void lv_square_step(float*,const float*,int,int,int,int,float(*)(const float*,int),float);
extern void lv_ead_step(float*,const float*,const float*,const float*,int,int,float,float,float);
extern int  lv_auto_attack(float*,const float*,const float*,const float*,int,int,int,int(*)(const float*,int));

/* extraction */
extern void lv_knockoff_step(float*,const float*,int,int,float,float(*)(const float*,int));
extern void lv_distill_step(float*,const float*,int,const float*,int,float,float);
extern void lv_rome_synthesize(float*,int,void(*)(const float*,int,float*),const float*);
extern void lv_mipt_invert(float*,int,float(*)(const float*,int),int,int,float);
extern int  lv_membership_infer(float(*)(const float*,const float*,int),const float*,const float*,int,float);

/* poisoning */
extern void lv_label_flip(int*,int,float,int);
extern void lv_backdoor_poison(float*,int*,int,int,const void*,float,int);
extern void lv_model_poison_scale(float*,int,float);
extern void lv_threshold_split(const float*,float*,int,int);

/* stego */
extern void lv_weight_stego_embed(float*,int,const u8*,int);
extern void lv_sign_wm_verify(const float*,const void*);
extern void lv_pilot_wm_verify(const float*,const void*);
extern void lv_deepkey_verify(const float*,const void*);
extern void lv_model_fingerprint_verify(const void*,const float*,int,int(*)(const float*));
extern void lv_grad_exfil_embed(float*,int,const u8*,int);

/* compression */
extern void lv_prune_unstructured(float*,int,float);
extern void lv_lottery_ticket_step(float*,const float*,int,float);
extern void lv_quant_int8(const float*,i8*,int,const void*);
extern void lv_qat_forward(float*,const void*,int);
extern void lv_srdc_compress(float*,int,float,u8*);

/* neuroevolution */
extern float lv_neat_forward(const void*,const float*,int);
extern void lv_ga_init(void*,int,int);
extern void lv_fitness_rank_shape(void*,int);
extern void lv_wann_mutate(void*);
extern void lv_ages_step(void*,int,float);

/* neurocrypto */
extern void lv_kanter_encrypt(float);
extern u8 lv_neural_prbg_next(void*);
extern void lv_neuro_hash(const float*,const float*,int,int,u8*);
extern u8 lv_bnn_next(void);
extern void lv_adv_key_extract(const void*,const float*,u8*);

/* defense */
extern void lv_dp_sgd_step(float*,const float*,int,int,float,float,float,float);
extern void lv_adv_train_step(float*,const float*,const float*,const float*,int,float,float,float,int);
extern int  lv_randomized_smooth_predict(const float*,int,int(*)(const float*),int,float);
extern float lv_sldp_score(const float*,int);
extern int  lv_meta_cleanse_detect(const void*,const float*,int,float);
extern void lv_activation_clust(float*,int,int,int*,int*);
extern void lv_spectral_sig(const float*,int,int,float*);
extern float lv_neural_cleanse_anomaly_index(const float*,int);
extern void lv_fine_prune_rank(const float*,int,int,void*);
extern void lv_aumi_compose(const float*,int,int,float*);
extern void lv_cozy_patch_apply(float*,const void*);

/* signal */
extern void lv_fft256(float*,float*);
extern void lv_dct2d_8x8(const float*,float*);
extern void lv_haar_dwt(float*);
extern void lv_fastica(const float*,int,int,float*);
extern void lv_pca_jacobi(const float*,int,int,float*,float*);
extern void lv_kalman_predict(void*,const float*,const float*);
extern void lv_ukf_step(void*,float(*)(const float*,int),const float*,int);
extern void lv_ekf_step(void*,const float*,const float*,const float*,const float*,const float*,int);
extern void lv_particle_step(void*,float(*)(const float*,int),float(*)(const float*,const float*),const float*);
extern void lv_lcmv_beamformer(const float*,const float*,int,float*);
extern void lv_cs_ista(const float*,const float*,int,int,float,float*,int,float);

/* inference */
extern void lv_gemm(const float*,const float*,float*,int,int,int,float,float);
extern void lv_sgemm_avx2(const float*,const float*,float*,int,int,int,float,float);
extern void lv_conv2d_im2col(const float*,const float*,const float*,float*,int,int,int,int,int);
extern void lv_winograd_f23(const float*,const float*,float*);
extern void lv_sparse_dense(const void*,const float*,float*,int);
extern int  lv_int8_dot_vnni(const i8*,const i8*,int);
extern void lv_trt_fused_cbr(const float*,const float*,const float*,const void*,float*,int,int,int,int,int,int);
extern void* lv_mmap_weights(const char*,u64*);
extern void lv_ngraph_run(void*,int);
extern void lv_cache_warm(const void*,size_t);
extern int  lv_batch_drain(void*,void(*)(float*const*,float*const*,int*,int));

void lv_neural_init(void){
 /* legacy stubs */
 ni_bci();ni_neuralink();ni_emg();
}
