#include "../include/leviathan.h"
/* sequence_analysis.c — DNA/RNA/protein sequence analysis.
 * GC content, melting temp, codon translation, motif matching. */
double lv_gc_content(const char*seq){int gc=0,n=0;while(*seq){char c=*seq++;if(c=='G'||c=='C'||c=='g'||c=='c')gc++;n++;}return n?(double)gc/n:0;}
double lv_melting_temp(const char*seq){int n=0;while(seq[n])n++;if(n<14)return 2*(n*2);/* Wallace rule */
 double gc=lv_gc_content(seq)*n;return 64.9+41*(gc-16.4)/n;}
static const char*lv_codon_table[64]={"K","N","K","N","T","T","T","T","R","S","R","S","I","I","I","M","T","T","T","T","R","S","R","S","I","I","I","I","Q","H","Q","H","P","P","P","P","R","R","R","R","L","L","L","L","E","D","E","D","A","A","A","A","G","G","G","G","V","V","V","V","*","Y","*","Y","S","S","S","S","*","C","W","C","L","F","L","F"};
void lv_translate(const char*dna,char*protein){int i=0;while(dna[i]&&dna[i+1]&&dna[i+2]){int idx=0;
 for(int j=0;j<3;j++){char c=dna[i+j];idx<<=2;if(c=='T'||c=='t')idx|=0;else if(c=='C'||c=='c')idx|=1;else if(c=='A'||c=='a')idx|=2;else if(c=='G'||c=='g')idx|=3;}
 protein[i/3]=lv_codon_table[idx][0];i+=3;}protein[i/3]=0;}
