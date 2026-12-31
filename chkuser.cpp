#include <stdio.h>
#include "file.h"
#include <string.h>
#include <stdlib.h>
#ifdef WIN32
#define strncasecmp strnicmp
#define strcasecmp stricmp
#else
#include <unistd.h>
#endif

#include "chkuser.h"
#include "strutl.h"

// Find the line of the users file for this userid, ignoring case.
static int FindUser(const char *userid, std::string &line)
{
	// A colon would let "userid:password" pass as a userid.
	if (!userid || !*userid || strchr(userid,':'))
		return 0;
	FILE *fp = f_open(Format("%s/etc/users",getenv("PBMHOME")).c_str(),"r");
	if (!fp)
		return 0;
	std::string start = std::string(userid)+":";
	int found = 0;
	while (!found && ReadLine(fp,line))
		found = !strncasecmp(line.c_str(),start.c_str(),start.size());
	fclose(fp);
	return found;
}

UserStatus CheckUserid(const char *userid, const char *password)
{
#ifdef _WIN32
    return GOOD_USER;
#endif

	std::string line;
	if (!password)
		password = "";
	if (!FindUser(userid,line))
		return BAD_USER;
	std::string goodpw = std::string(userid)+":"+password+":";
	if (!strncasecmp(line.c_str(),goodpw.c_str(),goodpw.size()))
		return GOOD_USER;
#ifdef PASSWORD
	if (!strcasecmp(password,PASSWORD))
		return GOOD_USER;
#endif
	return BAD_PASSWORD;
}

const char *CanonicalUserid(const char *userid)
{
	static std::string line;

	if (!FindUser(userid,line))
		return NULL;
	line.erase(line.find(':'));
	return line.c_str();
}

int UserExists(const char *userid)
{
	return FileHasLine(Format("%s/etc/users",getenv("PBMHOME")),std::string(userid)+":",1);
}

int DigestStatus(const char *userid)
{
	std::string line;

	if (!FindUser(userid,line))
		return 2;
	size_t last = line.rfind(':');
	return last > 0 ? line[last-1]-'0' : 2;
}

const char *UserAddress(const char *userid)
{
	static std::string line;

	if (!FindUser(userid,line))
		return "nobody";
	return line.c_str()+line.rfind(':')+1;
}

const char * GetUserOptions(const char *game,const char *userid)  /* This routine reads a file which     */
{                                    /* contains the size preference info   */
	static std::string line;     /* for each user on a separate line, in*/
	                             /* the form userid:size with no spaces.*/
	                             /* size is either "small", "medium",   */
	                             /* or "big".                           */

	FILE *fp = f_open(Format("%s/etc/%s.options",getenv("PBMHOME"),game).c_str(),"r");
	if (!fp)
		return NULL;

	std::string cmp = std::string(userid)+":";
	const char *option = NULL;
	while (!option && ReadLine(fp,line))
		if (!strncasecmp(line.c_str(),cmp.c_str(),cmp.size()))
			option = line.c_str()+line.rfind(':')+1;
	fclose(fp);
	return option;
}

void SetUserOptions(const char *game,const char *userid, const char *option)
{
    std::string line;         /*This routine creates a temp file, the    */
    FILE *rp,*wp;             /*first line of which tells the user's new */
                              /*size, followed by every line in the size */
                              /*file which DOESN'T refer to this user,   */
                              /*then temp replaces the size file.        */

    std::string fn = Format("%s/etc/%s.options",getenv("PBMHOME"),game);
    std::string tmpn = Format("%s/etc/tmp%s",getenv("PBMHOME"),game);
    wp = f_open(tmpn.c_str(),"w");
    if (!wp)
        return;
    rp = f_open(fn.c_str(),"r");

    fprintf(wp,"%s:%s\n",userid,option);

    if (rp) {
        std::string cmp = std::string(userid)+":";
        while (ReadLine(rp,line))
            if (strncasecmp(line.c_str(),cmp.c_str(),cmp.size()))
                fprintf(wp,"%s\n",line.c_str());
        fclose(rp);
    }

    f_close(wp);
    rename(tmpn.c_str(),fn.c_str());
}
