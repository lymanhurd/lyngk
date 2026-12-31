# lyngk
An implementation of the game Lyngk for deployment on Richard's PBeM server (www.gamerz.net/pbmserv).

The majority of the files in this project represent the framework provided by Gamerz, with bug fixes.  The game-specific files are those containing
the word "lyngk", e.g.,lyngk_main.cpp.

The file docs/Lyngk.html describes the rules and move notation used by Lyngk.  The LICENSE file gives the
conditions under which Richard Rognlie, the proprietor of Gamerz.net allows use of his base files
and all the same restrictions apply to the new content here.

## Playing test games on your own machine

You can play whole games from the command line, with the mail printed on the screen instead of
being sent. You need Linux with g++ and make (on Ubuntu, `sudo apt install g++ make`).

1. Build the program, in the folder with the source files:

   ```
   make
   ```

2. Set these environment variables. They last until you close the terminal.

   ```
   export PBMHOME=$HOME/pbmhome
   export PBMSENDMAIL=cat
   export SENDER=p1@example.com
   export INPUTFILE=/dev/null
   ```

   - PBMHOME is the folder where the games and users are kept.
   - PBMSENDMAIL is the program that sends mail. `cat` prints it instead.
   - SENDER is the address that the command came from. Replies and error messages go to it.
   - INPUTFILE is the mail that the command came in. Any text after its first blank line is passed
     on to the other player. `/dev/null` means no text.

3. Create the folders. The one under games must have the game's name, with the same capitals. The
   last three hold the results, and without them the end of a game is not recorded or announced.

   ```
   mkdir -p $PBMHOME/etc $PBMHOME/games/Lyngk $PBMHOME/ratings $PBMHOME/standings $PBMHOME/history
   ```

4. Create the users file, with a line `userid:password:0:address` for each player. Use made-up
   passwords, as they are stored and shown as plain text.

   ```
   echo "p1:pw1:0:p1@example.com" > $PBMHOME/etc/users
   echo "p2:pw2:0:p2@example.com" >> $PBMHOME/etc/users
   ```

   With only `userid:password` you can start a game, but every move is refused with "Invalid
   password entered".

5. Start a game:

   ```
   ./lyngk challenge p1 p2
   ```

   This prints the mail to the first player, then the mail to the second. The subject gives the
   board number, which is 101 for the first game.

6. Play. These moves work on board 101, as the layout depends only on the board number:

   ```
   ./lyngk move 101 p1 pw1 I,g5-g6
   ./lyngk preview 101 B,b2-b3
   ./lyngk move 101 p2 pw2 B,b2-b3
   ./lyngk show 101
   ./lyngk games
   ```

   `I,g5-g6` claims ivory, then moves the stack on g5 onto g6. docs/Lyngk.html explains the rules
   and the notation.

Some other commands to try:

| Command | What it does |
| --- | --- |
| `./lyngk challenge -stack6 p1 p2` | Starts a game with the stack6 rules |
| `./lyngk move 101 p1 pw1 undo` | Asks to take back a move |
| `./lyngk move 101 p2 pw2 accept` | Agrees to the other player's request |
| `./lyngk move 101 p1 pw1 resign` | Resigns on your turn. Before each player has made a few moves, it removes the game instead |
| `./lyngk standings` | Lists the players' ratings |

To start again with no games, delete the PBMHOME folder and repeat steps 3 and 4.

Other games written for the server can be tested in the same way, with their own program and a
folder under games with their own name.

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
