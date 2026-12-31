#pragma GCC diagnostic ignored "-Wparentheses"

#include <stdio.h>
#include "file.h"
#include <sys/stat.h>
#if defined(WIN32) && !defined(unix)
#define stat _stat
#else
#include <unistd.h>
#endif
#include <stdlib.h>
#include <string.h>

#include "gamefile.h"
#include "strutl.h"


char GameFile::begin = '(';
char GameFile::end = ')';
char GameFile::escape = '\\';

GameFile::GameFile()
{
	modified = 0;
	file = NULL;
	mode = 0;
	eof = 0;
	one = 0;
	tok = NULL;
	inentry = 0;
}

GameFile::~GameFile()
{
	Close();
}

int GameFile::Read(const char *gametype, const char *game)
{
	std::string name = Format("%s/games/%s/%s",getenv("PBMHOME"),gametype,game);
	Close();
	eof = 0;
	file = f_open(name.c_str(),"r");
	if (file) {
		struct stat fs;
		stat(name.c_str(),&fs);
		modified = fs.st_mtime;
		mode = 1; // read
		GetLine();
	}
	return file!=NULL;
}

void GameFile::GetLine(void)
{
	if (mode != 1)
		return;
	if (!ReadLine(file,line))
		eof = 1;
}

int GameFile::GetEntry(const char *entry)
{
	if (mode != 1)
		return 0;
	if (eof)
		return 0;
	while (line[0] != begin && !eof)
		GetLine();
	if (eof || line.compare(1,strlen(entry),entry))
		return 0;
	one = (line.size()-1 != strlen(entry));
	if (one) {
		line[0] = '[';
		line.erase(line.size()-1); // remove the last ')'
		tok = strtok(&line[0]+1+strlen(entry)," ");
	}
	return 1;
}

const char *GameFile::GetToken(void)
{
	if (mode != 1)
		return NULL;
	if (one) {
		char *t = tok;
		if (tok)
			tok = strtok(NULL," ");
		return t;
	} else {
		GetLine();
		if (eof || (line.size()==1 && line[0]==end))
			return NULL;
		if (line.size() > 1 && line[0] == escape && (line[1] == begin || line[1] == end || line[1] == escape))
			return line.c_str()+1;
	}
	return line.c_str();
}


int GameFile::Write(const char *gametype, const char *game)
{
	Close();
	// Write to a temporary file.  Close() puts it in place once it is complete,
	// so a crash or a full disk never damages the existing file.
	path = Format("%s/games/%s/%s", getenv("PBMHOME"),gametype,game);
	temp = Format("%s/games/%s/.%s.new", getenv("PBMHOME"),gametype,game);
	file = f_open(temp.c_str(),"w");
	if (file) {
		mode = 2; // write
		inentry = 0;
	}
	return file!=NULL;
}

GameFile &GameFile::PutEntry(const char *entry, int oneliner)
{
	if (mode != 2)
		return *this;
	CloseEntry();
	one = oneliner;
	fputc(begin, file);
	fputs(entry, file);
	if (!one)
		fputc('\n',file);
	inentry = 1;
	return *this;
}

GameFile &GameFile::PutToken(const char *token)
{
	if (mode != 2)
		return *this;
	if (one)
		fputc(' ', file);
	int start = 1;	// at the start of a line?
	for (const char *s = token; *s; s++) {
		// Nothing in a token may look like the end of its entry.
		if (one) {
			fputc(*s=='\n' || *s=='\r' ? ' ' : *s, file);
			continue;
		}
		if (start && (*s == begin || *s == end || *s == escape))
			fputc(escape, file);
		fputc(*s, file);
		start = (*s == '\n');
	}
	if (!one)
		fputc('\n', file);
	return *this;
}

GameFile &GameFile::PutToken(const int token)
{
	if (mode != 2)
		return *this;
	if (one)
		fputc(' ', file);
	fprintf(file,"%d",token);
	if (!one)
		fputc('\n', file);
	return *this;
}

void GameFile::CloseEntry(void)
{
	if (mode != 2)
		return;
	if (inentry) {
		fputc(end, file);
		fputc('\n', file);
		inentry = 0;
	}
}


int GameFile::Close(void)
{
	int ok = 1;
	CloseEntry();
	if (file && mode == 2) {
		ok = !fflush(file) && !ferror(file) && !fsync(fileno(file));
		if (fclose(file))
			ok = 0;
		if (ok) {
			// keep the previous version as a backup
			size_t slash = path.rfind('/')+1;
			std::string backup = path.substr(0,slash)+"."+path.substr(slash);
			unlink(backup.c_str());
#if defined(WIN32) && !defined(unix)
			rename(path.c_str(),backup.c_str());
#else
			if (link(path.c_str(),backup.c_str())) { /* no previous version */ }
#endif
			ok = !rename(temp.c_str(),path.c_str());
		}
		if (!ok)
			unlink(temp.c_str());
	} else if (file && mode) {
		f_close(file);
	}
	file = NULL;
	mode = 0;
	return ok;
}
