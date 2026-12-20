#pragma once
#include <openssl/pem.h>
using mbedtls_pk_context=EVP_PKEY*;
constexpr int MBEDTLS_PK_ECDSA=4;
inline void mbedtls_pk_init(mbedtls_pk_context* c){*c=nullptr;}
inline void mbedtls_pk_free(mbedtls_pk_context* c){EVP_PKEY_free(*c);}
inline int mbedtls_pk_parse_public_key(mbedtls_pk_context* c,const unsigned char* pem,size_t n){
 BIO* bio=BIO_new_mem_buf(pem,n);*c=PEM_read_bio_PUBKEY(bio,nullptr,nullptr,nullptr);BIO_free(bio);return *c?0:-1;
}
inline bool mbedtls_pk_can_do(const mbedtls_pk_context* c,int){return EVP_PKEY_base_id(*c)==EVP_PKEY_EC;}
inline int mbedtls_pk_verify(mbedtls_pk_context* c,int,const unsigned char* digest,size_t n,const unsigned char* sig,size_t len){
 EVP_PKEY_CTX* ctx=EVP_PKEY_CTX_new(*c,nullptr);
 const bool ok=ctx&&EVP_PKEY_verify_init(ctx)>0&&EVP_PKEY_CTX_set_signature_md(ctx,EVP_sha256())>0&&EVP_PKEY_verify(ctx,sig,len,digest,n)==1;
 EVP_PKEY_CTX_free(ctx);return ok?0:-1;
}
