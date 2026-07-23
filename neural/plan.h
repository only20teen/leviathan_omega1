/*
 * LEVIATHAN OMEGA — NEURAL PLAN
 * -----------------------------------------------------------------------------
 *  Operational neural layer covering 13 subdomains, blending offensive ML
 *  (model extraction, federated poisoning, BCI hijacking) with defensive
 *  primitives (differential privacy, certified robustness, neurocrypto).
 *
 *  All matrices stored row-major float32. Reference BLAS-scale GEMM in
 *  neural/inference/gemm.c, all higher layers call into it. No external
 *  ML framework — pure C, runtime-trained or pre-staged weights.
 *
 *  LAYOUT
 *  =====
 *  neural/
 *    plan.h               this file
 *    main.c               lv_neural_init() — wires all sub-mains
 *    core/                primitives, layers, training loops
 *      activations.c      sigmoid, tanh, relu, lrelu, gelu, swish, softmax
 *      init.c             He, Glorot, Lecun, orthogonal init
 *      layers.c           dense, conv2d, maxpool, batchnorm, dropout
 *      loss.c             MSE, BCE, CCE, hinge, contrastive, triplet
 *      optim.c            SGD, momentum, RMSProp, Adam, AdamW, LAMB
 *      backprop.c         reverse-mode autodiff over the layer graph
 *      mlp.c              multi-layer perceptron assembler + train
 *      cnn.c              small CNN (LeNet-style) for image tasks
 *      rnn.c              vanilla RNN cell + BPTT
 *      lstm.c             LSTM cell + BPTT
 *      gru.c              GRU cell + BPTT
 *      transformer.c     self-attention, multi-head, positional encoding
 *      autoencoder.c      encoder-decoder, denoising, variational
 *      gan.c              generator/discriminator, GAN + WGAN-GP training
 *      diffusion.c        DDPM noise schedule, reverse-process sampler
 *      replay_buffer.c    prioritized experience replay
 *      checkpoint.c       weight serialization / hot reload
 *
 *    bci/                 brain-computer interface attack/defense
 *      eeg_preprocess.c   band-pass, notch, ICA artifact removal
 *      csp.c              common spatial patterns filter bank
 *      motor_imagery.c    left/right hand imagery classifier (CSP+LDA)
 *      p300_detect.c      oddball P300 waveform detector
 *      ssvep_detect.c     steady-state visual evoked potential decoder
 *      neuralink_bridge.c Neuralink-style electrode stream hijack
 *      sensory_inject.c   evoked-potential injection via tDCS-shaped pulses
 *      intent_decode.c    imagined-speech phoneme decoder
 *      affect_read.c      EEG-based affect classifier (valence/arousal)
 *      bci_defense.c      adversarial-EEG detection + filtering
 *
 *    adversarial/         evasion attacks
 *      fgsm.c             Fast Gradient Sign Method
 *      pgd.c              Projected Gradient Descent
 *      cw.c               Carlini-Wagner L2 attack
 *      deepfool.c         minimal-norm perturbation
 *      jsma.c             Jacobian-based Saliency Map Attack
 *      adv_patch.c        physical-world adversarial patch optimizer
 *      boundary.c         Boundary / Decision-based attack (black-box)
 *      square.c           Square Attack (score-based, black-box)
 *      elastic.c          EAD (Elastic-Net attack)
 *      auto_attack.c      ensemble auto-attack harness
 *
 *    extraction/          model stealing
 *      knockoff.c         active-learning knockoff net (Tramer)
 *      distill.c          dark-knowledge distillation
 *      rome.c             ROW-Mining-Extraction (data-free)
 *      mipt.c             Model Inversion by Partitioning Targets
 *      membership_inf.c   membership inference (loss-based)
 *      gan_steal.c        active learning with surrogate GAN data
 *      side_leak.c        timing/cache side-channel model extraction
 *      activation_steal.c activation-thief via cache timing
 *
 *    poisoning/           training-time attacks
 *      label_flip.c       label-flipping attack
 *      backdoor.c         BadNets trigger injection
 *      tbt_backdoor.c     Triggerless, Bijective, Targeted backdoor
 *      model_poison.c     Byzantine-robust FL poisoning (scaling, Krum-bypass)
 *      threshold.c       norm-bounding threshold defense bypass
 *      sweep.c           power-sweep poisoning
 *      data_vali_bypass.c bypass of FL data validation
 *      grad_ascent_poison.c gradient-ascent poison for backprop chain
 *
 *    stego/               neural steganography / watermarking
 *      weight_stego.c     LSB + sign-bit weight channel
 *      sign_watermark.c   sign-of-weights zero-bit watermark (RIGA)
 *      pilot_wm.c         pilot-coeff watermark (Uchida)
 *      deepkey.c          exponential weighting for key-binding
 *      trigger_backdoor.c backdoor-as-watermark
 *      model_fingerprint.c NN fingerprinting (unique decision boundaries)
 *      exfil_via_grad.c   gradient-noise exfiltration channel
 *
 *    compression/         model compression
 *      prune.c            magnitude + structured pruning
 *      lottery_ticket.c   iterative magnitude pruning (IMP)
 *      quant_int8.c       post-training int8 quantization
 *      qat.c              quantization-aware training
 *      huffman_code.c     weight Huffman coding
 *      distill_compact.c  knowledge distillation to compact student
 *      weight_share.c     weight tying / hashing
 *      srdc.c             sparse-refined deep compression pipeline
 *
 *    neuroevolution/      evolutionary architecture search
 *      neat.c             NEAT — complexifying topology
 *      ga_arch.c          fixed-topology GA over hyperparams
 *      fitness_shaping.c  rank-cutoff / WANN shared-weight fitness
 *      mutation.c         structural mutation (add node/edge)
 *      crossover.c        NEAT crossover operator
 *      wann.c             Weight-Agnostic Neural Networks
 *      ages.c             Aging evolutionary search
 *
 *    neurocrypto/         neural cryptography
 *      tpm.c              Tree Parity Machine key exchange (Kanter-Verter)
 *      kanter.c           Kanter-Kisin-Verter channel-encryption
 *      ggm.c              Geometric Arithmetic Mixer (diffusion layer)
 *      neural_prbg.c      NN-based pseudorandom bit generator
 *      neuro_hash.c       Neural hash commitment
 *      bnn_cipher.c       BinNN-stream cipher
 *      adversarial_keys.c keys encoded as adversarial examples
 *
 *    defense/             defensive ML
 *      dp_sgd.c           differentially-private SGD (DPSGD)
 *      adv_train.c        adversarial training loop
 *      randomize_smooth.c randomized smoothing (Cohen)
 *      cert_robust.c      Lipschitz-bound certification
 *      sldp.c             stable dispersion-score pruning of poisoned updates
 *      meta_neural cleanse.c
 *      activation_clust.c activation clustering backdoor defense
 *      spectral_sig.c    spectral signatures of poisoning defense
 *      neural_cleanse.c   neural cleanse (stripping backdoors)
 *      fine_prune.c       Fine-Pruning backdoor mitigation
 *      aumi.c             augmenting unstable model inversion
 *      cozy_patch.c       preemptive cozy patches
 *
 *    signal/              neural signal processing
 *      fft.c              iterative-radix Cooley-Tukey FFT
 *      dct.c              DCT-II for image patches
 *      wavelet.c          Haar + Daubechies-4 wavelet transform
 *      csp_filter.c       spatial-filter bank builder
 *      ica.c              FastICA decomposition
 *      pca.c              PCA via SVD (Jacobi)
 *      kalman.c           linear Kalman filter
 *      ukf.c             unscented Kalman filter (sigma points)
 *      ekf.c             extended Kalman filter
 *      particle.c         particle filter (SMC)
 *      beamformer.c       LCMV beamformer for array mics
 *      compress_sense.c   compressed sensing (L1 recovery)
 *
 *    inference/           runtime inference engines
 *      gemm.c             cache-tiled naive GEMM
 *      sgemm.c            SIMD (AVX2/AVX-512) GEMM
 *      im2col_gemm.c      im2col + GEMM convolution
 *      winograd.c         Winograd convolution (F(2x2,3x3))
 *      sparse_inference.c CSR-block sparse inference
 *      quant_kernels.c    int8 dot kernels (AVX-VNNI)
 *      lut_inference.c    BNN LUT inference
 *      trt_fused.c        layer-fusion pseudo-pipeline
 *      mmap_weights.c     memory-mapped weight file loader
 *      ngraph_compile.c   graph-IR topological compile
 *      cache_warm.c       KWC warmup scheduler
 *      batched_stream.c   continuous batching scheduler
 *
 *  Total: 100+ files organized by subdomain. Each exports an entry point
 *  and is wired into neural/main.c → lv_neural_init() runs all self-tests.
 * -----------------------------------------------------------------------------
 */
#ifndef NEURAL_PLAN
#define NEURAL_PLAN
#endif
