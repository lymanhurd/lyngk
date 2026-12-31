#ifndef SENDMAIL_H
#define SENDMAIL_H

#include "lists.h"
#include "chkuser.h"

// Who the server's mail is from, and who runs it.  These come from the
// environment variables PBMSERVERADDR, PBMADMINADDR and PBMADMINNAME.
const char *ServerAddress(void);
const char *AdminAddress(void);
const char *AdminName(void);

void MIME_Header(FILE *fp);
void MIME_Middle(FILE *fp);
void MIME_Footer(FILE *fp,int append_ad);

class Mail:public StringList {
protected:
	FILE *_fp;
    int append_ad;
    char *boardno;
public:
	Mail(char *boardno=NULL,const int ad=1);
	~Mail();
	FILE *fp(char *from=NULL);
	Mail &Add(const char *address);
	Mail &AddList(StringList &sl);
	Mail &AddUser(const char *name);
	Mail &AddUserList(StringList &sl);
};

#endif

