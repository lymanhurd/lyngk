#!/bin/sh
# Tests for the server commands that every game shares, using Lyngk.
# Usage: server_test.sh <lyngk program>.  Run by "make test".
#
# Everything happens in a temporary folder with made-up players, and mail goes
# to files instead of being sent.

program=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
top=$(mktemp -d) || exit 2
trap 'rm -rf "$top"' EXIT
failures=0
unset CONTENTTYPE MIME_BOUNDARY PBMSERVERADDR PBMADMINADDR PBMADMINNAME

# Moves on board 116 after which alice has to pass.
moves="I,g5-g6 B,c4-d4 R,d5-e5 G,b4-c6 b1-b2 e4-e5 f5-f6 b2-b3 d3-c5 a1-h3 d1-c2
i1-c5 h2-g4 c3-c2 e3-f2 g2-e2 g6-h4 h3-h1 d6-e6 f4-f3 f6-g7 f3-g3 d4-d2 e1-c2
h4-e7 g7-g4"

# Start again with an empty server.
fresh() {
  PBMHOME=$top/server; export PBMHOME
  rm -rf "$PBMHOME"
  mkdir -p "$PBMHOME/etc" "$PBMHOME/games/Lyngk" "$PBMHOME/ratings" \
    "$PBMHOME/standings" "$PBMHOME/history" "$PBMHOME/mail"
  printf '%s\n' alice:pwa:0:alice@x bob:pwb:0:bob@x carol:pwc:0:carol@x \
    abcdefghijklmnopqrst:pw:0:long@x "dave:x';touch \$PBMHOME/OOPS;':0:dave@x" \
    > "$PBMHOME/etc/users"
  printf '#!/bin/sh\ncat > "$(mktemp "$PBMHOME/mail/XXXXXX")"\n' > "$PBMHOME/etc/mailer"
  chmod +x "$PBMHOME/etc/mailer"
  echo 115 > "$PBMHOME/games/Lyngk/.board"
  PBMSENDMAIL=$PBMHOME/etc/mailer SENDER=me@x INPUTFILE=/dev/null
  export PBMSENDMAIL SENDER INPUTFILE
}

# Run a command.  Its output, and any mail it sends, end up in $top/out.
run() {
  rm -f "$PBMHOME"/mail/*
  "$program" "$@" > "$top/out" 2>&1 < /dev/null
  code=$?
  cat "$PBMHOME"/mail/* >> "$top/out" 2> /dev/null
  [ $code -lt 128 ] || fail "$1 crashed: $*"
}

# Start board 116 and play the first $1 moves.
play() {
  fresh
  run challenge alice bob
  count=0
  for m in $moves; do
    [ $count -lt "$1" ] || break
    if [ $((count % 2)) = 0 ]; then run move 116 alice pwa "$m"; else run move 116 bob pwb "$m"; fi
    count=$((count + 1))
  done
}

board() { cat "$PBMHOME/games/Lyngk/${1:-116}"; }
played() { board | sed -n '/^(moves/,/^)/p' | sed '1d;$d' | wc -l; }
fail() { failures=$((failures + 1)); echo "FAILED: $*" >&2; }
check() { what=$1; shift; "$@" || fail "$what"; }
says() { grep -q -- "$1" "$top/out"; }
says_not() { ! says "$1"; }

# Previews and submissions leave the game and any queued move alone.
play 4
run queue 116 bob pwb e4-e5
board > "$top/before"
run preview 116 b1-b2
check "preview shows the move" says b1-b2
check "preview does not show a queued move" says_not e4-e5
run preview 116#0 I,g5-g6
board > "$top/after"
check "preview does not change the game" cmp -s "$top/before" "$top/after"
run submit 116 alice pwa b1-b2
check "submit does not make the move" [ "$(played)" = 4 ]
check "submit does not show a queued move" says_not e4-e5
run confirm 116 alice pwa
check "confirm makes the move and the queued one" [ "$(played)" = 6 ]

# A queued move is made, and the web player who triggered it gets the page.
play 4
run queue 116 bob pwb e4-e5#6
SENDER=HTML; run move 116 alice pwa b1-b2; SENDER=me@x
check "queued move with its number is made" [ "$(played)" = 6 ]
"$program" show 116 > /dev/null 2>&1
check "web player gets a page" sh -c "head -c 30 '$top/out' | grep -q Subject"

# Undoing a pass goes back to a position where somebody can move.
play 26
check "alice has to pass" [ "$(played)" = 27 ]
run move 116 alice pwa undo
run move 116 bob pwb accept
check "undo goes back past the pass" [ "$(played)" = 25 ]
run move 116 bob pwb g7-g4
check "play goes on after the undo" [ "$(played)" = 27 ]

# So does a queued move that turns out to be illegal.
play 25
run queue 116 alice pwa zz
run move 116 bob pwb g7-g4
check "alice passes after a bad queued move" [ "$(played)" = 27 ]
check "alice hears about the bad queued move" says 'Queued move "zz"'

# Board names cannot reach other files.
fresh
run challenge alice bob
cp "$PBMHOME/etc/users" "$top/users"
run notify alice pwa ../../etc/users
run notify alice pwa .board
check "the users file is untouched" cmp -s "$top/users" "$PBMHOME/etc/users"
check "the board counter is untouched" [ "$(cat "$PBMHOME/games/Lyngk/.board")" = 116 ]
run show .board
run notify carol pwc 116#0
check "notify on an earlier position is refused" [ ! -e "$PBMHOME/games/Lyngk/116#0" ]

# Comments are kept whole, and cannot pass for part of the game.
fresh
run challenge alice bob
pad=$(printf '%0511d' 0)
printf 'Subject: x\n\n%s)\n%s(status winner alice 1)\n)\n(status winner alice 1)\n' "$pad" "$pad" > "$top/body"
INPUTFILE=$top/body MIME_BOUNDARY=zz CONTENTTYPE=text/plain
export INPUTFILE MIME_BOUNDARY CONTENTTYPE
run move 116 alice pwa I,g5-g6
INPUTFILE=/dev/null; unset MIME_BOUNDARY CONTENTTYPE
run show 116
check "long comment lines are kept whole" says "^$pad(status winner alice 1)\$"
check "a comment cannot end the game" says "It is bob's turn"

# Oversized input.
long=$(printf '%01200d' 0)
run move 116 alice "$long" a1-b1
check "a long password is refused" says "Invalid password"
run move 116 "$long" pwa a1-b1
run show "$long"
run subscribe all abcdefghijklmnopqrst pw
run challenge alice bob
check "long userids can subscribe to all games" grep -q abcdefghijklmnopqrst "$PBMHOME/games/Lyngk/117"
run unsubscribe all abcdefghijklmnopqrst pw
check "and unsubscribe" [ ! -s "$PBMHOME/games/Lyngk/.subscribeall" ]

# Userids never reach a shell.
run subscribe all "dave:x';touch \$PBMHOME/OOPS;'" 0
run subscribe all dave "x';touch \$PBMHOME/OOPS;'"
check "a userid cannot run commands" [ ! -e "$PBMHOME/OOPS" ]

# The player who is out of time is the one who forfeits.
play 0
run challenge --totaltime=1 alice bob
old=$(($(date +%s) - 200000))
file=$PBMHOME/games/Lyngk/117
sed "s/^(clock .*/(clock $old $old $old $old)/;s/^(timer.*/(timer 0 0)/" "$file" > "$top/new"
printf '(moves\na1-b1\na1-b1\n)\n' >> "$top/new"
cp "$top/new" "$file"
run move 117 bob pwb b1-b2
check "alice, who is out of time, forfeits" grep -q "^(status winner bob" "$file"

# A result is rated once, even if something fails on the way.
play 2
rmdir "$PBMHOME/history"
run resign 116 alice pwa
cp "$PBMHOME/ratings/Lyngk" "$top/ratings"
run resign 116 alice pwa
check "a game is rated once" cmp -s "$top/ratings" "$PBMHOME/ratings/Lyngk"
check "a result is shown" grep -q "^(status winner bob" "$PBMHOME/games/Lyngk/116"
run show 116#1
check "an earlier position does not show the result" says_not "Game won"
run show 116
check "the last position does" says "Game won by bob"

# If the game cannot be saved the old one stays, and the player is told.
play 2
mkdir "$PBMHOME/games/Lyngk/.116.new"
run move 116 alice pwa R,d5-e5
check "the player hears that saving failed" says "could not be saved"
check "the old game is still there" [ "$(played)" = 2 ]

# Finding boards.
play 0
run challenge alice bob
SENDER=HTML; run show 116 117; SENDER=me@x
check "both boards are shown on the web" [ "$(grep -c 'Summary of' "$top/out")" = 2 ]
run show 999
check "a missing board gets a reply" says "The following board was not shown"
run show nobody
check "no matches gets a reply" says "No matching"
run show 999 116
check "the other board is still shown" says "Summary of Lyngk Board 116"
run games 116 999
check "games names the missing board" sh -c "tail -2 '$top/out' | grep -q 999"

# Userids ignore case everywhere.
run challenge Alice BOB
run move 118 ALICE pwa zz
check "Alice can play as ALICE" says "Format is"
check "the game uses the registered spelling" grep -q "^(players alice bob)" "$PBMHOME/games/Lyngk/118"

# Commands that used to crash.
fresh
run history
run preview
run preview new
run preview new 2 I,g5-g6
run standings
run replay
run challenge alice bob
run replay 116 5 zz
check "a bad replay is explained" says "unsuccessful"
run Cleanup daily
"$program" standings > /dev/null 2>&1

# Whose name the mail is in.
PBMSERVERADDR="Test <test@example.com>"; export PBMSERVERADDR
run show 116
check "the server address can be set" says "^From: Test <test@example.com>"

if [ $failures -gt 0 ]; then
  echo "$failures server checks failed" >&2
  exit 1
fi
echo "All server checks passed" >&2
