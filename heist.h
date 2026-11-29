#ifndef HEIST_H
#define HEIST_H

#include <iostream>
#include <fstream>
#include <string>
#include <ctime>
#include <cstdlib>
using namespace std;

// enums utilized for rows, game state, and menu choices
enum WordRow
{
    Word1,
    Word2
};
enum GameState
{
    Menu,
    Playing,
    Won,
    Lost,
    Exit
};
enum MenuChoice
{
    NewGame = 1,
    LeaderScoreBoard,
    About,
    Rules,
    ExitGame
};

// Class Begin: Tile
struct Tile
{
    char tileLetter;
    bool filled;
    Tile(char ltr = ' ', bool f = false) : tileLetter(ltr), filled(f) {}
    friend ostream &operator<<(ostream &out, const Tile &t);
    friend istream &operator>>(istream &in, Tile &t);
};

// Class Begin: Clue
struct Clue
{
    char clueLetter;
    int cluePosition;
    WordRow clueRow;
    Clue(char ltr = ' ', int pos = 0, WordRow r = Word1) : clueLetter(ltr), cluePosition(pos), clueRow(r) {}
    bool operator==(const Clue &o) const { return clueLetter == o.clueLetter && cluePosition == o.cluePosition && clueRow == o.clueRow; }
};

// Class Begin: Location
struct Location
{
    string locName;
    char letterClueLoc;
    int boardPosLoc;
    WordRow locRow;
    bool locSearchFlag;
    Location(string nm = "", char ltr = ' ', int pos = 0, WordRow r = Word1, bool s = false)
        : locName(nm), letterClueLoc(ltr), boardPosLoc(pos), locRow(r), locSearchFlag(s) {}
    friend ostream &operator<<(ostream &out, const Location &loc);
    friend istream &operator>>(istream &in, Location &loc);
};

// Class Begin: DynamicArray
template <class T>
class DynamicArray
{
private:
    T *arr;
    int cnt, cap;
    // expands heap buffer when array fills up
    void growArr()
    {
        int nc = (cap == 0) ? 4 : cap * 2;
        T *tmp = new T[nc];
        for (int i = 0; i < cnt; i++)
            tmp[i] = arr[i];
        delete[] arr;
        arr = tmp;
        cap = nc;
    }

public:
    DynamicArray(int c = 4) : cnt(0), cap(c > 0 ? c : 4) { arr = new T[cap]; }
    DynamicArray(const DynamicArray &o) : cnt(o.cnt), cap(o.cap)
    {
        arr = new T[cap];
        for (int i = 0; i < cnt; i++)
            arr[i] = o.arr[i];
    }
    DynamicArray &operator=(const DynamicArray &o)
    {
        if (this != &o)
        {
            delete[] arr;
            cnt = o.cnt;
            cap = o.cap;
            arr = new T[cap];
            for (int i = 0; i < cnt; i++)
                arr[i] = o.arr[i];
        }
        return *this;
    }
    ~DynamicArray() { delete[] arr; }
    void add(const T &v)
    {
        if (cnt == cap)
            growArr();
        arr[cnt++] = v;
    }
    int size() const { return cnt; }
    T &operator[](int i) { return arr[i]; }
    const T &operator[](int i) const { return arr[i]; }
    void rmAt(int idx)
    {
        if (idx < 0 || idx >= cnt)
            return;
        for (int i = idx; i < cnt - 1; i++)
            arr[i] = arr[i + 1];
        cnt--;
    }
};

// Class Begin: GameException
class GameException
{
    string errMsg;

public:
    GameException(const string &msg) : errMsg(msg) {}
    string what() const { return errMsg; }
};

// Class Begin: TileRack
class TileRack
{
private:
    // raw dma code commented out after template refactor:
    // Tile* rawTiles; int rawCap;
    DynamicArray<Tile> tiles;
    DynamicArray<int> posArr;
    DynamicArray<WordRow> rowArr;
    int count;

public:
    TileRack() : tiles(15), posArr(15), rowArr(15), count(0) {}
    void addTile(char ltr, int pos, WordRow r);
    bool rmTile(int pos, WordRow r);
    void display() const;
    int getCnt() const { return count; }
    string getLtrs() const;
    string operator+(const TileRack &o) const { return getLtrs() + " " + o.getLtrs(); }
};
// Class Begin: Cottage
class Cottage
{
private:
    // Aggregation: Cottage utilizes pointers to Location objects that can exist outside it
    // raw dma commented out: Location** rawLocCache;
    DynamicArray<Location *> LocCache;

public:
    Cottage();
    Cottage(const Cottage &o);
    Cottage &operator=(const Cottage &o);
    ~Cottage();
    Location &getLoc(int idx);
    void displayLocations() const;
};

// Class Begin: Scrabble
class Scrabble
{
private:
    // jagged raw dma commented out: Tile** jaggedRows;
    DynamicArray<Tile> wordOne, wordTwo;

public:
    Scrabble();
    void placeLetter(const Clue &cl);
    bool isRowDone(WordRow r) const;
    string getWord(WordRow r) const;
    void display() const { cout << *this; }
    friend ostream &operator<<(ostream &out, const Scrabble &brd);
    friend istream &operator>>(istream &in, Scrabble &brd);
};

// Class Begin: LeaderBoard
class LeaderBoard
{
public:
    void display() const;
    void addScore(const string &det, const string &res, int cred, int tLeft, const string &culp);
};

#endif