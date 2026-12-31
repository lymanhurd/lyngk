// Tests for Lyngk.  Run with "make test".
//
// Most of the work is done by RandomGames: it plays random games and, at every
// position, compares Lyngk with the small, separate version of the rules in
// this file.  The two share no code, so a mistake in either shows up as a
// difference.  The other tests cover particular rules and past bugs.
//
// Usage: lyngk_test [games per mode] [first board number]

#include <algorithm>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

// The tests set up positions and ask questions that the game keeps private.
#define private public
#define protected public
#include "../lyngk.h"
#undef private
#undef protected

using std::map;
using std::pair;
using std::set;
using std::string;
using std::vector;

static int failures = 0;

static void Check(bool ok, const string &what) {
  if (!ok && ++failures <= 20) {
    std::cerr << "FAILED: " << what << std::endl;
  }
}

// ---------------------------------------------------------------- Rules model

static const int COLS = 9;
static const int HEIGHTS[COLS] = {1, 4, 7, 6, 7, 6, 7, 4, 1};
// Each intersection is placed at (column, line), where line is the line of the
// printed board, counted from the top.  This is the line of row 1 per column.
static const int FIRST_LINE[COLS] = {6, 9, 12, 11, 12, 11, 12, 9, 6};
static const string COLORS = "-IBRGKJ";  // index 1-5 can be claimed

struct Point { int col, row, line; };
static vector<Point> points;
static map<pair<int, int>, int> point_at;    // (column, line) -> point
static vector<vector<vector<int> > > rays;   // point -> direction -> points

static void BuildGeometry() {
  for (int col = 0; col < COLS; col++) {
    for (int row = 0; row < HEIGHTS[col]; row++) {
      Point p = {col, row, FIRST_LINE[col] - 2 * row};
      point_at[std::make_pair(p.col, p.line)] = points.size();
      points.push_back(p);
    }
  }
  static const int STEPS[6][2] = {{0, 2}, {0, -2}, {1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
  rays.assign(points.size(), vector<vector<int> >(6));
  for (size_t i = 0; i < points.size(); i++) {
    for (int d = 0; d < 6; d++) {
      pair<int, int> at(points[i].col + STEPS[d][0], points[i].line + STEPS[d][1]);
      while (point_at.count(at)) {
        rays[i][d].push_back(point_at[at]);
        at.first += STEPS[d][0];
        at.second += STEPS[d][1];
      }
    }
  }
}

struct Position {
  vector<string> stacks;  // one per point, top piece first
  int claimed[4];         // two per player, 0 if not yet claimed
  int removed[2];
  bool stack6;
};

typedef vector<pair<int, int> > MoveList;

static int Owner(const Position &pos, int i) {
  if (pos.stacks[i].empty()) return -1;
  int color = COLORS.find(pos.stacks[i][0]);
  for (int k = 0; k < 4; k++) {
    if (pos.claimed[k] == color) return k / 2;
  }
  return -1;
}

// The first stack met in each direction.
static set<int> Reachable(const Position &pos, int from) {
  set<int> found;
  for (int d = 0; d < 6; d++) {
    for (size_t k = 0; k < rays[from][d].size(); k++) {
      if (!pos.stacks[rays[from][d][k]].empty()) {
        found.insert(rays[from][d][k]);
        break;
      }
    }
  }
  return found;
}

// Everywhere a stack can get to, including bounces off its owner's stacks.
// The stack may pass over the spot it started from, but not end there.
static set<int> Destinations(const Position &pos, int player, int from) {
  set<int> found = Reachable(pos, from);
  Position lifted = pos;
  lifted.stacks[from] = "";
  if (Owner(pos, from) != player) return found;
  set<int> links;
  links.insert(from);
  vector<int> todo(found.begin(), found.end());
  while (!todo.empty()) {
    int at = todo.back();
    todo.pop_back();
    if (pos.stacks[at][0] != pos.stacks[from][0] || !links.insert(at).second) continue;
    set<int> next = Reachable(lifted, at);
    found.insert(next.begin(), next.end());
    todo.insert(todo.end(), next.begin(), next.end());
  }
  found.erase(from);
  return found;
}

static bool CanStack(const Position &pos, int player, int from, int to) {
  const string &src = pos.stacks[from], &dest = pos.stacks[to];
  int owner = Owner(pos, from);
  if (owner == 1 - player) return false;
  if (owner == -1 && src.size() < dest.size()) return false;
  if (src.size() + dest.size() > (pos.stack6 ? 6u : 5u)) return false;
  for (size_t i = 0; i < src.size(); i++) {
    if (src[i] != 'J' && dest.find(src[i]) != string::npos) return false;
  }
  return true;
}

static MoveList LegalMoves(const Position &pos, int player) {
  MoveList moves;
  for (size_t from = 0; from < points.size(); from++) {
    if (pos.stacks[from].empty() || pos.stacks[from][0] == 'J') continue;
    set<int> to = Destinations(pos, player, from);
    for (set<int>::iterator it = to.begin(); it != to.end(); ++it) {
      if (CanStack(pos, player, from, *it)) moves.push_back(std::make_pair((int) from, *it));
    }
  }
  return moves;
}

static bool CanClaim(const Position &pos, int player, int color) {
  return pos.claimed[2 * player + 1] == 0 &&
    std::find(pos.claimed, pos.claimed + 4, color) == pos.claimed + 4;
}

static Position AfterClaim(Position pos, int player, int color) {
  pos.claimed[2 * player + (pos.claimed[2 * player] ? 1 : 0)] = color;
  for (size_t i = 0; i < points.size() && !pos.stack6; i++) {
    if (pos.stacks[i].size() == 5 && Owner(pos, i) == player) {
      pos.stacks[i] = "";
      pos.removed[player]++;
    }
  }
  return pos;
}

static bool CanMove(const Position &pos, int player) {
  if (!LegalMoves(pos, player).empty()) return true;
  for (int color = 1; color <= 5; color++) {
    if (CanClaim(pos, player, color) &&
        !LegalMoves(AfterClaim(pos, player, color), player).empty()) {
      return true;
    }
  }
  return false;
}

// The owner of a stack of six, which wins a stack6 game at once, or -1.
static int StackOfSixOwner(const Position &pos) {
  for (size_t i = 0; i < points.size(); i++) {
    if (pos.stacks[i].size() == 6 && Owner(pos, i) != -1) return Owner(pos, i);
  }
  return -1;
}

// The winner once nobody can move, or -1 for a draw.
static int Winner(const Position &pos) {
  if (StackOfSixOwner(pos) != -1) return StackOfSixOwner(pos);
  for (size_t height = 5; height > 0; height--) {
    int count[2] = {0, 0};
    if (height == 5) {
      count[0] = pos.removed[0];
      count[1] = pos.removed[1];
    }
    for (size_t i = 0; i < points.size(); i++) {
      if (pos.stacks[i].size() == height && Owner(pos, i) != -1) count[Owner(pos, i)]++;
    }
    if (count[0] != count[1]) return count[0] > count[1] ? 0 : 1;
  }
  return -1;
}

// ------------------------------------------------------------ Driving the game

class TestGame : public Lyngk {
 public:
  TestGame(const string &board, bool stack6) {
    players.Init().Add("alice").Add("bob");
    boardno = strdup(board.c_str());
    parameters.Init();
    if (stack6) parameters.Add("-stack6");
    Init();
  }
  ~TestGame() { free(boardno); }

  // Set up a board written the way the game prints it, using "-" for empty.
  void SetBoard(const char *text) {
    std::istringstream in(text);
    for (int line = 0; line <= 12; line++) {
      for (int col = 0; col < COLS; col++) {
        if (!point_at.count(std::make_pair(col, line))) continue;
        string stack;
        in >> stack;
        const Point &p = points[point_at[std::make_pair(col, line)]];
        for (size_t i = 0; i < 6; i++) {
          PutAt(p.row, p.col * 6 + i, stack != "-" && i < stack.size() ? stack[i] : '.');
        }
      }
    }
  }
  void SetClaimed(int a, int b, int c, int d) {
    player_colors_.Init().Add(a).Add(b).Add(c).Add(d);
  }

  Position Get() {
    Position pos;
    pos.stack6 = game_mode_[0];
    for (int i = 0; i < 4; i++) pos.claimed[i] = player_colors_[i];
    for (int i = 0; i < 2; i++) pos.removed[i] = stacks_[i];
    for (size_t p = 0; p < points.size(); p++) {
      string stack;
      for (int i = 0; i < 6; i++) {
        char piece = GetAt(points[p].row, points[p].col * 6 + i);
        if (piece != '.') stack += piece;
      }
      pos.stacks.push_back(stack);
    }
    return pos;
  }

  bool Allows(int player, int from, int to) {
    return CanMoveStack(player, points[from].row, points[from].col,
                        points[to].row, points[to].col, true);
  }
};

static string MoveName(int from, int to) {
  char name[32];
  snprintf(name, sizeof(name), "%c%d-%c%d", 'a' + points[from].col, points[from].row + 1,
           'a' + points[to].col, points[to].row + 1);
  return name;
}

// ----------------------------------------------------------------------- Tests

// The example of a Lyngk move in the help page: with blue claimed, b4 can
// reach e2 by way of b1 and c3.
static void HelpPageBounce() {
  TestGame game("1", false);
  game.SetBoard("     -    G    G      "
                "       KJ   R        "
                "     I    B    K     "
                "  B    G    R    B   "
                "     KG   R    G     "
                "  -    J    K    G   "
                "G    -    G    I    B"
                "  -    RK   K    R   "
                "     BI   I    R     "
                "  BJ   -    I    B   "
                "     K    KI   R     "
                "       R    -        "
                "     I    B    I     ");
  game.SetClaimed(2, 0, 0, 0);
  Check(game.MakeMove("b4-e2") != NULL, "help page bounce b4-e2 is allowed");
  Check(game.Get().stacks[point_at[std::make_pair(4, 10)]] == "BKI", "b4-e2 makes the stack BKI");
}

// A stack of the same color only counts as a link if it can be reached.
static void BounceNeedsALine() {
  TestGame game("1", false);
  const char *board = "     -    -    -      "
                      "       -    -        "
                      "     -    -    -     "
                      "  -    -    -    -   "
                      "     -    -    -     "
                      "  -    -    -    -   "
                      "B    -    -    -    -"
                      "  -    -    -    -   "
                      "     -    -    -     "
                      "  -    -    -    -   "
                      "     -    -    R     "
                      "       -    -        "
                      "     -    B    -     ";
  game.SetBoard(board);  // a1 and e1 are blue, g2 is red
  game.SetClaimed(2, 0, 0, 0);
  Check(game.MakeMove("a1-g2") == NULL, "a1-g2 cannot bounce off e1, which is not in line");
}

// Coming back to the start would be a way to pass, which is not allowed.
static void MoveCannotEndWhereItBegan() {
  TestGame game("116", false);
  game.SetClaimed(2, 3, 0, 0);
  for (size_t i = 0; i < points.size(); i++) {
    Check(!game.Allows(0, i, i), MoveName(i, i) + " ends where it began");
  }
  Check(game.MakeMove("b1-b1") == NULL, "b1-b1 is refused");
}

static void NumberedAndTournamentLayouts() {
  TestGame first("101", false), again("101", false), other("102", false);
  Check(first.Get().stacks == again.Get().stacks, "a board name always gives the same layout");
  Check(first.Get().stacks != other.Get().stacks, "numbered boards have different layouts");
  TestGame a1("a1", false), a2("a2", false), b1("b1", false);
  Check(a1.Get().stacks != a2.Get().stacks, "tournament boards a1 and a2 have different layouts");
  Check(a1.Get().stacks != b1.Get().stacks, "tournament boards a1 and b1 have different layouts");
}

// Old games are replayed from their moves, so a board's layout must never
// change.  This is what board 101 looked like before the game had its own
// random number generator.
static void LayoutsNeverChange() {
  static const char *ROWS[] = {"GIGKKKRGB", " GGJRGIK ", " RJIBKBI ", " BBBKIIR ",
                               "  RRRBK  ", "  IGJGI  ", "  B K R  "};
  TestGame game("101", false);
  for (int row = 0; row < 7; row++) {
    for (int col = 0; col < COLS; col++) {
      if (!game.OnBoard(row, col)) continue;
      Check(game.GetAt(row, col * 6) == ROWS[row][col], "board 101 keeps its layout");
    }
  }
}

// Extra characters are likely to be a typing mistake.
static void WholeMoveIsRead() {
  TestGame game("116", false);
  Check(game.MakeMove("g5-g6xyz") == NULL, "g5-g6xyz is refused");
  Check(game.MakeMove("I,g5-g66") == NULL, "I,g5-g66 is refused");
}
static void WholeMoveIsAccepted() {
  TestGame game("116", false);
  const char *played = game.MakeMove("i,G5-g6");
  Check(played != NULL && !strcmp(played, "I,g5-g6"), "i,G5-g6 is played as I,g5-g6");
}

// If nobody makes a stack of six, stacks of five decide a stack6 game.
static void Stack6CountsFives() {
  TestGame game("1", true);
  game.SetBoard("     IBRGK -   -      "
                "       -    -        "
                "     -    -    -     "
                "  -    -    -    -   "
                "     -    -    -     "
                "  -    -    -    -   "
                "-    -    -    -    -"
                "  -    -    -    -   "
                "     -    -    -     "
                "  -    -    -    -   "
                "     -    -    -     "
                "       -    -        "
                "     -    -    BIRG  ");
  game.SetClaimed(1, 0, 2, 0);
  Check(game.GetWinner() == 0, "one stack of five beats one stack of four in stack6");
}

static void RandomGame(int number, bool stack6) {
  std::ostringstream name;
  name << number;
  TestGame game(name.str(), stack6);
  unsigned int seed = number * 7919u + 13;
#define PICK(n) ((seed = seed * 1103515245u + 12345u), (seed >> 8) % (n))

  for (int turn = 0; turn < 300; turn++) {
    std::ostringstream label;
    label << (stack6 ? "stack6" : "normal") << " game " << number << " turn " << turn + 1 << ": ";
    const string where = label.str();
    Position pos = game.Get();
    int player = game.CurrentPlayer();

    bool can_move[2] = {CanMove(pos, 0), CanMove(pos, 1)};
    bool over = StackOfSixOwner(pos) != -1 || (!can_move[0] && !can_move[1]);
    const char *winner = NULL;
    bool game_over = game.IsGameOver(winner);
    Check(game_over == over, where + (over ? "game should be over" : "game ended too early"));
    if (over) {
      int expected = Winner(pos);
      if (game_over) {
        Check(expected == -1 ? winner == NULL
              : winner != NULL && !strcmp(winner, game.players[expected]), where + "wrong winner");
      }
      return;
    }

    Check((bool) game.MustSkip() == !can_move[player],
          where + (can_move[player] ? "turn wrongly skipped" : "turn should be skipped"));
    Position after = game.Get();
    Check(after.stacks == pos.stacks && after.removed[0] == pos.removed[0] &&
          after.removed[1] == pos.removed[1] &&
          std::equal(pos.claimed, pos.claimed + 4, after.claimed),
          where + "asking whether a player can move changed the position");
    if (!can_move[player]) {
      game.moves.Add("--");
      continue;
    }

    MoveList moves = LegalMoves(pos, player);
    set<pair<int, int> > legal(moves.begin(), moves.end());
    for (size_t from = 0; from < points.size(); from++) {
      for (size_t to = 0; to < points.size(); to++) {
        bool expected = legal.count(std::make_pair((int) from, (int) to));
        Check(game.Allows(player, from, to) == expected,
              where + MoveName(from, to) + (expected ? " should be legal" : " should be illegal"));
      }
    }

    // Now and then, or if there is no other way to move, claim a color first.
    string claim;
    if (moves.empty() || PICK(6) == 0) {
      int start = PICK(5);
      for (int i = 0; i < 5 && claim.empty(); i++) {
        int color = 1 + (start + i) % 5;
        if (!CanClaim(pos, player, color)) continue;
        MoveList with_claim = LegalMoves(AfterClaim(pos, player, color), player);
        if (!with_claim.empty()) {
          moves = with_claim;
          claim = string(1, COLORS[color]) + ",";
        }
      }
    }
    pair<int, int> chosen = moves[PICK(moves.size())];
    string move = claim + MoveName(chosen.first, chosen.second);
    const char *played = game.MakeMove(move.c_str());
    Check(played != NULL, where + move + " was refused");
    if (played == NULL) return;
    game.moves.Add(played);
  }
  Check(false, "game did not finish");
#undef PICK
}

int main(int argc, char **argv) {
  int games = argc > 1 ? atoi(argv[1]) : 100;
  int first = argc > 2 ? atoi(argv[2]) : 1;

  // Send the game's error messages nowhere instead of mailing them.
  setenv("SENDER", "HTML", 1);
  setenv("INPUTFILE", "/dev/null", 1);
  setenv("PBMHOME", "/nonexistent", 1);
  if (!freopen("/dev/null", "w", stdout)) return 2;

  BuildGeometry();
  HelpPageBounce();
  BounceNeedsALine();
  MoveCannotEndWhereItBegan();
  NumberedAndTournamentLayouts();
  LayoutsNeverChange();
  WholeMoveIsRead();
  WholeMoveIsAccepted();
  Stack6CountsFives();
  for (int i = 0; i < games; i++) {
    RandomGame(first + i, false);
    RandomGame(first + i, true);
  }

  if (failures) {
    std::cerr << failures << " checks failed" << std::endl;
    return 1;
  }
  std::cerr << "All tests passed (" << games << " normal and " << games
            << " stack6 games)" << std::endl;
  return 0;
}
