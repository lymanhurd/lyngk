# lyngk
An implementation of the game Lyngk for deployment on Richard's PBeM server (www.gamerz.net/pbmserv).

The majority of the files in this project represent the framework provided by Gamerz, with bug fixes.  The game-specific files are those containing
the word "lyngk", e.g.,lyngk_main.cpp.

The file docs/Lyngk.html describes the rules and move notation used by Lyngk.  The LICENSE file gives the
conditions under which Richard Rognlie, the proprietor of Gamerz.net allows use of his base files
and all the same restrictions apply to the new content here.

## Tests

Run `make test`. It checks a few specific positions, then plays 100 normal and 100 stack6 random
games, comparing every position with a separate version of the rules in tests/lyngk_test.cpp.
To play more games, build it and run, for example, `./lyngk_test 400`.

It then runs tests/server_test.sh, which plays through the server's commands (move, queue, preview,
undo and so on) in a temporary folder with a stand-in for sendmail.

## Running a test server

Set these environment variables so that mail does not look as if it came from gamerz.net:

- PBMSERVERADDR: who the mail is from, e.g., "Test Server <pbmserv@example.com>"
- PBMADMINADDR: who is told about errors in the server
- PBMADMINNAME: the name that reminders are signed with
- PBMSENDMAIL: the command that sends mail
