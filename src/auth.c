#include "daily.h"

#ifdef __APPLE__
#include <CommonCrypto/CommonKeyDerivation.h>
#else
#include <openssl/evp.h>
#endif
void auth(int signup){
    char *email=value("select trim($j->>'email')"), *pw=value("select $j->>'password'");
    if(!strchr(email,'@') || strlen(pw)<8 || strlen(pw)>256)fail(400,"請輸入有效信箱及至少八碼的密碼");
    char *salt=signup?value("select hex(randomblob(16))"):value("select salt from users where email=trim($j->>'email') collate nocase");
    unsigned char key[32]; char hash[65];
#ifdef __APPLE__
    if(CCKeyDerivationPBKDF(kCCPBKDF2,pw,strlen(pw),(unsigned char*)salt,strlen(salt),kCCPRFHmacAlgSHA256,210000,key,32))fail(500,"驗證失敗");
#else
    if(PKCS5_PBKDF2_HMAC(pw,(int)strlen(pw),(unsigned char*)salt,(int)strlen(salt),210000,EVP_sha256(),32,key)!=1)fail(500,"驗證失敗");
#endif
    for(int i=0;i<32;i++)snprintf(hash+i*2,3,"%02x",key[i]);
    if(signup){
        if(!*value("select trim($j->>'name')"))fail(400,"請填寫暱稱");
        write_sql(sqlite3_mprintf("insert into users values(null,trim($j->>'email'),trim($j->>'name'),%Q,%Q)",salt,hash));
    }
    user=atoi(value(sqlite3_mprintf("select id from users where email=trim($j->>'email') collate nocase and hash=%Q",hash)));
    if(!user)fail(401,"信箱或密碼有誤");
    char *token=value("select lower(hex(randomblob(32)))");
    write_sql(sqlite3_mprintf("insert into sessions values(%Q,$u,unixepoch()+604800)",token));
    printf("Set-Cookie: sid=%s; HttpOnly; SameSite=Strict; Path=/; Max-Age=604800%s\r\n",token,getenv("DAILY_HTTPS")?"; Secure":"");
}
