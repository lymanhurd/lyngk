#ifndef CHKUSER_H
#define CHKUSER_H

typedef enum {
	GOOD_USER,
	BAD_PASSWORD,
	BAD_USER
} UserStatus;

UserStatus CheckUserid(const char *userid, const char *password);

// The userid as it is spelled in the users file, or NULL if there is no such
// user.  Case is ignored.
const char *CanonicalUserid(const char *userid);

// Is there a user with exactly this userid?
int UserExists(const char *userid);

const char *UserAddress(const char *userid);

int DigestStatus(const char *userid);

const char *GetUserOptions(const char *game, const char *userid);

void SetUserOptions(const char *game, const char *userid, const char *option);

#endif
