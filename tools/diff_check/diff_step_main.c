#include "viceroy_diff_bridge.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
static uint8_t ram[0x100000];
int main(int argc,char **argv){
    int idx,n,i; int16_t args[4]; uint32_t base; FILE *fp; char *end; long value;
    if(argc<4){fprintf(stderr,"usage: %s state.bin ds_base_hex function [args...]\n",argv[0]);return 2;}
    errno=0; value=strtol(argv[2],&end,16);
    if(errno || *end || value<0 || value>0xF0000)return 2;
    base=(uint32_t)value;
    for(idx=0;idx<vdiff_func_count();idx++)if(!strcmp(argv[3],vdiff_func_name(idx)))break;
    n=vdiff_func_nargs(idx);
    if(n<0 || n>4 || argc!=4+n){fprintf(stderr,"unknown function or wrong argument count\n");return 2;}
    for(i=0;i<n;i++){errno=0;value=strtol(argv[i+4],&end,0);if(errno||*end||value<-32768||value>65535)return 2;args[i]=(int16_t)value;}
    fp=fopen(argv[1],"rb");
    if(!fp){perror(argv[1]);return 1;}
    if(fread(ram,1,sizeof ram,fp)!=sizeof ram || fgetc(fp)!=EOF){fclose(fp);fprintf(stderr,"expected 1 MiB RAM image\n");return 1;}
    fclose(fp);
    if(vdiff_load_ram(ram,base)){fprintf(stderr,"invalid snapshot\n");return 1;}
    printf("%s returned %d\n",argv[3],(int)vdiff_call(idx,args,n));
    return vdiff_export_ram(ram,base)!=0;
}
