#pragma once
#include <openssl/evp.h>
using mbedtls_md_info_t=EVP_MD;
using mbedtls_md_context_t=EVP_MD_CTX*;
constexpr int MBEDTLS_MD_SHA256=6;
inline const EVP_MD* mbedtls_md_info_from_type(int){return EVP_sha256();}
inline int mbedtls_md(const EVP_MD* md,const unsigned char* data,size_t n,unsigned char* hash){return EVP_Digest(data,n,hash,nullptr,md,nullptr)==1?0:-1;}
inline void mbedtls_md_init(mbedtls_md_context_t* c){*c=nullptr;}
inline int mbedtls_md_setup(mbedtls_md_context_t* c,const EVP_MD*,int){*c=EVP_MD_CTX_new();return *c?0:-1;}
inline int mbedtls_md_starts(mbedtls_md_context_t* c){return EVP_DigestInit_ex(*c,EVP_sha256(),nullptr)==1?0:-1;}
inline int mbedtls_md_update(mbedtls_md_context_t* c,const unsigned char* d,size_t n){return EVP_DigestUpdate(*c,d,n)==1?0:-1;}
inline int mbedtls_md_finish(mbedtls_md_context_t* c,unsigned char* digest){return EVP_DigestFinal_ex(*c,digest,nullptr)==1?0:-1;}
inline void mbedtls_md_free(mbedtls_md_context_t* c){EVP_MD_CTX_free(*c);}
