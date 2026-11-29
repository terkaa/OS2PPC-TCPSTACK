/* OS/2 PPC native LAN device bootstrap, EXPERIMENTAL.
   Based on REMOTEFS PPC ELF disassembly. No frame transmission.
   A native OS/2 personality program MUST successfully resolve these
   imported symbols and possess the namespace root capability.
   ABI and access from an ordinary OS/2 executable not yet verified. */
#include <string.h>
#include <stdio.h>
#include "XKLOG.H"
#include "BRIDGENS.H"
#include "XKDIAG.H"

/* Imported symbols observed in DOSCALLS.DLL / REMOTEFS.
   Function signatures are reconstructed (not original IBM headers). */
extern bridge_word ns_root_dir;
extern int NS_ConvertUnicodeToPath(const bridge_uchar *, const bridge_uchar *,
                                   bridge_word, bridge_word *, bridge_word *);
extern int NS_Resolve(bridge_word, bridge_word, bridge_word,
                      bridge_word *, bridge_word *, bridge_word *, bridge_word *);
extern void NS_Free(bridge_word);
extern int mk_msg_call(bridge_word, bridge_word, const void *, void *);

#define RPC_DD_OPEN    0x000CC58EUL
#define RPC_DD_CLOSE   0x000CC58FUL
#define RPC_DD_GETINFO 0x000CC588UL
#define RPC_DD_SETINFO 0x000CC589UL

static int to_unicode(const char *s, bridge_uchar *out, unsigned cap)
{
    unsigned i;
    for (i=0; s[i]; ++i) {
        if (i+1 >= cap || (unsigned char)s[i] >= 128) return -1;
        out[i] = (bridge_uchar)(unsigned char)s[i];
    }
    out[i] = 0;
    return 0;
}

/* Pass a device-relative name, for example: \"eth0\".
   Exact IBM Ethernet device name NOT established; caller chooses it.
   root is imported rather than assumed to be a numeric constant. */
int bridge_resolve_lan(const char *device, bridge_word *port)
{
    bridge_uchar name[128], slash[2];
    char path[128];
    bridge_word path_obj=0, path_status=0;
    bridge_word o0=0, found=0, o2=0, o3=0;
    int rc;
    if (!port || !device || !device[0] || strlen(device)>100) return BRIDGE_BAD_ARG;
    strcpy(path, "devices/");
    strcat(path, device);
    if (to_unicode(path,name,128)!=0) return BRIDGE_BAD_ARG;
    slash[0]='/'; slash[1]=0;
    if (ns_root_dir==0) return BRIDGE_NO_ROOT;
    XDBG("B00","before NS_ConvertUnicodeToPath");
    rc=NS_ConvertUnicodeToPath(name,slash,1UL,&path_status,&path_obj);
    XDBGRC("B01","NS_ConvertUnicodeToPath returned",rc);
    if(rc) return BRIDGE_CONVERT_FAIL;
    /* REMOTEFS: r3=root, r4=path, r5=2, outputs r6..r9.
       Port in second output (r7) observed at dev_open+0x2bc. */
    XDBG("B02","before NS_Resolve");
    rc=NS_Resolve(ns_root_dir,path_obj,2UL,&o0,&found,&o2,&o3);
    XDBGRC("B03","NS_Resolve returned",rc);
    if (path_obj) NS_Free(path_obj);
    if(rc) return BRIDGE_RESOLVE_FAIL;
    if(!found) return BRIDGE_NOT_FOUND;
    *port=found;
    return 0;
}

int bridge_open_device(bridge_word device_port, bridge_word *opened_port)
{
    bridge_word request[1], reply[2];
    int rc;
    if(!device_port || !opened_port) return BRIDGE_BAD_ARG;
    request[0]=3UL; reply[0]=0; reply[1]=0;
    XDBG("B10","before DD_Open mk_msg_call");
    rc=mk_msg_call(device_port,RPC_DD_OPEN,request,reply);
    XDBGRC("B11","DD_Open mk_msg_call returned",rc);
    if(rc) {
        printf("LANIO: DD_Open transport rc=%d\n",rc);
        return BRIDGE_RPC_FAIL;
    }
    printf("XDBG B12 DD_Open reply status=%lu handle=%08lx\n",
       (unsigned long)reply[0],(unsigned long)reply[1]);fflush(stdout);
    if(reply[0]) {
        printf("LANIO: DD_Open driver status=%lu\n",(unsigned long)reply[0]);
        return BRIDGE_DEVICE_FAIL;
    }
    if(!reply[1]) return BRIDGE_EMPTY_HANDLE;
    *opened_port=reply[1];
    return 0;
}

/* IBM LIBDDDRV.SO generic Close, method index 7.
   This is the same verified wrapper already used by LAN99. */
int bridge_close_device(bridge_word opened_port)
{
    bridge_word request[1],reply[1];
    int rc;
    if(!opened_port)return BRIDGE_BAD_ARG;
    request[0]=0UL;reply[0]=0UL;
    XDBG("B13","before DD_Close mk_msg_call");
    rc=mk_msg_call(opened_port,RPC_DD_CLOSE,request,reply);
    XDBGRC("B14","DD_Close mk_msg_call returned",rc);
    if(rc){printf("LANIO: DD_Close transport rc=%d\n",rc);return BRIDGE_RPC_FAIL;}
    return (int)reply[0];
}

int bridge_getinfo(bridge_word opened_port, bridge_word output[4])
{
    bridge_word request[1],reply[5];
    int rc;
    if(!opened_port || !output) return BRIDGE_BAD_ARG;
    request[0]=1UL;
    memset(reply,0,sizeof(reply));
    rc=mk_msg_call(opened_port,RPC_DD_GETINFO,request,reply);
    if(rc) return BRIDGE_RPC_FAIL;
    if(reply[0]) return BRIDGE_DEVICE_FAIL;
    output[0]=reply[1]; output[1]=reply[2]>>2;
    output[2]=reply[3]; output[3]=reply[4];
    return 0;
}

int bridge_set_rx(bridge_word opened_port, bridge_word app_port,
                  bridge_word ethertype)
{
    bridge_word callback=app_port, type=ethertype;
    bridge_word request[5], reply[1];
    int rc;
    if(!opened_port || !app_port || ethertype>0xffffUL)
        return BRIDGE_BAD_ARG;
    request[0]=3UL;
    request[1]=(bridge_word)&callback;
    request[2]=4UL; /* one word, as in IBM generated DD_SetInfo */
    request[3]=(bridge_word)&type;
    request[4]=4UL; /* one EtherType */
    reply[0]=0;
    printf("XDBG B20 DD_SetInfo input handle=%08lx cbport=%08lx type=%04lx\n",
      (unsigned long)opened_port,(unsigned long)app_port,(unsigned long)ethertype);fflush(stdout);
    XDBG("B21","before DD_SetInfo mk_msg_call");
    rc=mk_msg_call(opened_port,RPC_DD_SETINFO,request,reply);
    XDBGRC("B22","DD_SetInfo mk_msg_call returned",rc);
    if(rc)return BRIDGE_RPC_FAIL;
    XDBGRC("B23","DD_SetInfo driver reply",reply[0]);
    return (int)reply[0];
}
