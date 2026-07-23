#include "../include/leviathan.h"
/* acoustic_cryptanalysis.c — acoustic cryptanalysis of RSA (Shamir-Tromer).
 * Different CPU operations emit different ultrasonic frequencies. By
 * analyzing the acoustic spectrum during RSA signing, extract key bits. */
void lv_acoustic_rsa_analyze(const double*spectrum,int n_bins,double fs,double*key_bits,int key_len){
 /* RSA modular reduction emits a frequency proportional to the operand size.
  * Identify the dominant frequency per window; bit = 1 if freq > threshold. */
 int window=n_bins/key_len;
 for(int k=0;k<key_len;k++){double mx=0;int mx_bin=0;
  for(int i=k*window;i<(k+1)*window&&i<n_bins;i++)if(spectrum[i]>mx){mx=spectrum[i];mx_bin=i;}
  double f=mx_bin*fs/n_bins;
  key_bits[k]=(f>15000)?1:0; /* toy threshold */
 }
}
