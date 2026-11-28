#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <random>
#include <vector>
using namespace std;
mt19937_64 rng(chrono::steady_clock::now().time_since_epoch().count());
const uint64_t RANDOM = rng();
#ifdef SZ
const int N = SZ;
#else
const int N = 3;
#endif
#ifdef THRESH
const int thresh = THRESH;
#else
const int thresh = N;
#endif
int k;
size_t cntsims = 0;
size_t depth = 1;
chrono::high_resolution_clock Clock;
auto start = Clock.now();
const int BSZ = (N * N + 3) / 4;
struct TestBoard
{
  unsigned char v[BSZ]{};
  bool pl = 1;
  inline int get(int i, int j) const
  {
    i = i * N + j;
    return (v[i >> 2] >> (2 * (i & 3))) & 3;
  }
  inline void set(int i, int j, int k)
  {
    const int o = get(i, j);
    i = i * N + j;
    v[i >> 2] += (k - o) * (1 << (2 * (i & 3)));
  }
  bool operator==(const TestBoard &x) const
  {
    for (int i = 0; i < BSZ; i++)
      if (v[i] != x.v[i])
        return 0;
    return 1;
  }
  bool operator!=(const TestBoard &x) const
  {
    for (int i = 0; i < BSZ; i++)
      if (v[i] != x.v[i])
        return 1;
    return 0;
  }
  void do_move(int i, int j)
  {
    set(i, j, pl);
    pl ^= 1;
  }
};
bool check(const TestBoard &board, int player)
{
  int mxcnt = 0, cnt;
  for (int i = 0; i < N; i++)
  {
    cnt = 0;
    for (int j = 0; j < N; j++)
    {
      if (board.get(i, j) == player)
        cnt++;
      else
        cnt = 0;
      mxcnt = max(mxcnt, cnt);
    }
  }
  for (int j = 0; j < N; j++)
  {
    cnt = 0;
    for (int i = 0; i < N; i++)
    {
      if (board.get(i, j) == player)
        cnt++;
      else
        cnt = 0;
      mxcnt = max(mxcnt, cnt);
    }
  }
  for (int diff = 1 - N; diff < N; diff++)
  {
    cnt = 0;
    for (int i = 0; i < N; i++)
      if (i + diff >= 0 && i + diff < N)
      {
        if (board.get(i, i + diff) == player)
          cnt++;
        else
          cnt = 0;
        mxcnt = max(mxcnt, cnt);
      }
  }
  for (int sum = 0; sum < 2 * N - 1; sum++)
  {
    cnt = 0;
    for (int i = 0; i < N; i++)
      if (sum - i >= 0 && sum - i < N)
      {
        if (board.get(i, sum - i) == player)
          cnt++;
        else
          cnt = 0;
        mxcnt = max(mxcnt, cnt);
      }
  }
  return mxcnt >= thresh;
}
int side(const TestBoard &board)
{
  int x_count = 0, o_count = 0;
  for (int i = 0; i < N; i++)
  {
    for (int j = 0; j < N; j++)
    {
      x_count += (board.get(i, j) == 1);
      o_count += (board.get(i, j) == 0);
    }
  }
  return ((x_count - o_count == 1) ? 0 : 1);
}
int status(const TestBoard &board)
{
  int nf_count = 0;
  for (int i = 0; i < N; i++)
    for (int j = 0; j < N; j++)
      nf_count += board.get(i, j) == 2;
  if (check(board, 1))
    return 1;
  if (check(board, 0))
    return 0;
  if (nf_count)
    return 2;
  return 3;
}
vector<pair<int, int>> gen(const TestBoard &board)
{
  if (status(board) != 2)
    return {};
  vector<pair<int, int>> vaild;
  for (int i = 0; i < N; i++)
    for (int j = 0; j < N; j++)
      if (board.get(i, j) != 1 && board.get(i, j) != 0)
        vaild.push_back({i, j});
  return vaild;
}
int randgame(TestBoard board)
{
  int pl = side(board);
  vector<pair<int, int>> moves = gen(board);
  shuffle(moves.begin(), moves.end(), rng);
  while (status(board) == 2)
  {
    auto move2 = moves.back();
    board.do_move(move2.first, move2.second);
    moves.pop_back();
  }
  return status(board);
}
const int NW = N * N;
vector<vector<tuple<int, int, int>>> adj(1);
vector<pair<double, double>> nodes_vals(1);
vector<bool> ck(1);
int cur_id = 0, old_cur_id = 0;
TestBoard curboard;
void init(TestBoard board, int board_id)
{
  if (adj[board_id].size())
    return;
  vector<pair<int, int>> moves = gen(board);
  for (auto &[u, v] : moves)
    adj[board_id].push_back({++cur_id, u, v});
}
tuple<int, int, int> max_uctpos(int board_id)
{
  double max_uctval = -1e9;
  vector<int> max_uctmoves;
  int index = 0;
  for (auto &[id, u, v] : adj[board_id])
  {
    double uctval =
        (nodes_vals[id].second ? (nodes_vals[id].second - nodes_vals[id].first) /
                                         nodes_vals[id].second +
                                     sqrt(2 * log(nodes_vals[board_id].second) / nodes_vals[id].second)
                               : INFINITY);
    if (uctval > max_uctval)
    {
      max_uctval = uctval;
      max_uctmoves = {index};
    }
    else if (uctval == max_uctval)
      max_uctmoves.push_back(index);
    index++;
  }
  return adj[board_id][max_uctmoves[rng() % max_uctmoves.size()]];
}
tuple<int, int, int> bestmove(int board)
{
  pair<pair<int, double>, tuple<int, int, int>> res = {{-1, -1}, {}};
  for (auto &[i, u, v] : adj[board])
    res = max(res, {{nodes_vals[i].second, (double)1 - nodes_vals[i].first / nodes_vals[i].second}, {i, u, v}});
  return res.second;
}
pair<int, vector<pair<int, int>>> pv(int board)
{
  vector<pair<int, int>> res;
  auto tmpboard = curboard;
  while (adj[board].size())
  {
    auto [i, u, v] = bestmove(board);
    res.push_back({u, v});
    tmpboard.do_move(u, v);
    board = i;
  }
  return {status(tmpboard), res};
}
void do_simulation(int board, int cntsims)
{
  auto tmpboard = curboard;
  vector<int> pos_stack;
  while (adj[board].size())
  {
    pos_stack.push_back(board);
    auto [u, v, w] = max_uctpos(board);
    tmpboard.do_move(v, w);
    board = u;
  }
  pos_stack.push_back(board);
  if (nodes_vals[board].second)
  {
    init(tmpboard, board);
    if (adj[board].size())
    {
      auto [u, v, w] = max_uctpos(board);
      tmpboard.do_move(v, w);
      board = u;
      pos_stack.push_back(board);
    }
  }
  if (pos_stack.size() - 1 > depth)
  {
    cout << "depth " << pos_stack.size() - 1 << " nps "
         << (int)((double)(cur_id - old_cur_id) * 1.0e9 /
                  chrono::duration_cast<chrono::nanoseconds>(Clock.now() -
                                                             start)
                      .count())
         << " sps "
         << (int)((double)(cntsims) * 1.0e9 /
                  chrono::duration_cast<chrono::nanoseconds>(Clock.now() -
                                                             start)
                      .count())
         << " nodes " << cur_id << " pv ";
    auto [stat, PV] = pv(pos_stack[0]);
    for (auto &i : PV)
      cout << "(" << i.first << "," << i.second << ") ";
    cout << "score ";
    if (stat > 1)
      cout << (int)(log(((double)nodes_vals[pos_stack[0]].first /
                         (nodes_vals[pos_stack[0]].second -
                          nodes_vals[pos_stack[0]].first))) /
                    log(1.5) * 100 * (curboard.pl ? 1 : -1))
           << endl;
    else
      cout << "#" << (stat ? 1 : -1) * (int)PV.size() << endl;
  }
  depth = max(depth, pos_stack.size() - 1);
  int randres = randgame(tmpboard);
  auto pl = tmpboard.pl;
  reverse(pos_stack.begin(), pos_stack.end());
  for (auto &i : pos_stack)
  {
    if (randres == 3)
      nodes_vals[i].first += 0.5;
    else if (pl == randres)
      nodes_vals[i].first += 1;
    nodes_vals[i].second += 1;
    pl ^= 1;
  }
}
int main()
{
  int nmoves;
  cin >> k >> nmoves;
  for (int i = 0; i < N; i++)
    for (int j = 0; j < N; j++)
      curboard.set(i, j, 2);
  for (int x = 0; x < nmoves; x++)
  {
    int u, v;
    cin >> u >> v;
    curboard.do_move(u, v);
  }
  int id = 0;
  while (status(curboard) == 2)
  {
    depth = 0;
    cntsims = 0;
    start = Clock.now();
    while (chrono::duration_cast<chrono::nanoseconds>(Clock.now() - start).count() < k * 1e9)
    {
      adj.resize(adj.size() + NW);
      nodes_vals.resize(nodes_vals.size() + NW);
      ck.resize(ck.size() + NW);
      do_simulation(id, ++cntsims);
      ck.resize(cur_id + 1);
      adj.resize(cur_id + 1);
      nodes_vals.resize(cur_id + 1);
    }
    int nps =
        (double)(cur_id - old_cur_id) * 1.0e9 /
        chrono::duration_cast<chrono::nanoseconds>(Clock.now() - start).count();
    cout << "depth " << depth << " nps " << nps << " sps "
         << (int)((double)(cntsims) * 1.0e9 /
                  chrono::duration_cast<chrono::nanoseconds>(Clock.now() -
                                                             start)
                      .count())
         << " nodes " << cur_id
         << " pv ";
    auto [stat, PV] = pv(id);
    for (auto &i : PV)
      cout << "(" << i.first << "," << i.second << ") ";
    cout << "score ";
    if (stat > 1)
      cout << (int)(log(((double)nodes_vals[id].first /
                         (nodes_vals[id].second -
                          nodes_vals[id].first))) /
                    log(1.5) * 100 * (curboard.pl ? 1 : -1))
           << endl;
    else
      cout << "#" << (stat ? 1 : -1) * (int)PV.size() << endl;
    pair<int, int> move;
    cin >> move.first >> move.second;
    int cur_i = -1;
    for (int i = 0; i < adj[id].size(); i++)
      if (move == pair<int, int>{get<1>(adj[id][i]), get<2>(adj[id][i])})
        cur_i = i;
    if (cur_i != -1)
    {
      auto [u, v, w] = adj[id][cur_i];
      curboard.do_move(v, w);
      id = u;
    }
    else
    {
      cout << "Invaild move" << endl;
      exit(0);
    }
    old_cur_id = cur_id;
  }
  int res = status(curboard);
  if (res == 1)
    cout << "The first player won" << endl;
  else if (res == 0)
    cout << "The second player won" << endl;
  else
    cout << "Draw" << endl;
}