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

// Class Begin: Character
class Character
{
protected:
    string characterName, characterRole, nationality;
    bool isCulprit, interviewed;
    char letterClueChar;
    int boardPosChar;
    WordRow clueRowChar;

public:
    Character(const string &nm, const string &rl, const string &nat, char ltr, int pos, bool culp = false)
        : characterName(nm), characterRole(rl), nationality(nat), isCulprit(culp), interviewed(false),
          letterClueChar(ltr), boardPosChar(pos), clueRowChar(Word2) {}
    virtual ~Character() {}
    virtual void display() const = 0;
    virtual bool canIntvw(int) const { return true; }
    string getName() const { return characterName; }
    string getRole() const { return characterRole; }
    string getNat() const { return nationality; }
    char getLtr() const { return letterClueChar; }
    int getPos() const { return boardPosChar; }
    bool isIntvwDone() const { return interviewed; }
    void setIntvw(bool v) { interviewed = v; }
    bool getCulprit() const { return isCulprit; }
    void setCulprit(bool v) { isCulprit = v; }
    friend ostream &operator<<(ostream &out, const Character &ch);
    friend istream &operator>>(istream &in, Character &ch);
    friend class GameEngine;
};

// Class Begin: Victim
class Victim : public Character
{
public:
    Victim(const string &nm, const string &nat, char ltr, int pos) : Character(nm, "Victim", nat, ltr, pos) {}
    void display() const { cout << characterName << " - Business Owner (Victim), " << nationality; }
    bool canIntvw(int cred) const { return cred >= 80; }
};

// Class Begin: Detective
class Detective : public Character
{
    int credibility, turns;
    TileRack rack;

public:
    Detective(const string &nm, int cred = 100) : Character(nm, "Detective", "Player", ' ', 0), credibility(cred), turns(0) {}
    void display() const { cout << characterName << " (Detective)"; }
    void cutCred(int amt) { credibility = (credibility - amt < 0) ? 0 : credibility - amt; }
    int getCred() const { return credibility; }
    int getTurns() const { return turns; }
    void setTurns(int v) { turns = v; }
    TileRack &getRack() { return rack; }
};

// Class Begin: Suspect
class Suspect : virtual public Character
{
public:
    Suspect(const string &nm, const string &rl, const string &nat, char ltr, int pos) : Character(nm, rl, nat, ltr, pos) {}
    void display() const { cout << characterName << " (" << characterRole << "), " << nationality; }
};

// Class Begin: BusinessRelations
class BusinessRelations : virtual public Suspect
{
public:
    BusinessRelations(const string &nm, const string &rl, const string &nat, char ltr, int pos)
        : Character(nm, rl, nat, ltr, pos), Suspect(nm, rl, nat, ltr, pos) {}
    bool canIntvw(int cred) const { return (characterRole == "PA") ? (cred >= 35) : (cred >= 50); }
};

// Class Begin: CloseRelations
class CloseRelations : virtual public Suspect
{
public:
    CloseRelations(const string &nm, const string &rl, const string &nat, char ltr, int pos)
        : Character(nm, rl, nat, ltr, pos), Suspect(nm, rl, nat, ltr, pos) {}
    bool canIntvw(int cred) const { return (characterRole == "Child") ? (cred >= 75) : true; }
};

// Class Begin: HouseHelp
class HouseHelp : virtual public Suspect
{
public:
    HouseHelp(const string &nm, const string &rl, const string &nat, char ltr, int pos)
        : Character(nm, rl, nat, ltr, pos), Suspect(nm, rl, nat, ltr, pos) {}
};

// Class Begin: Partner
class Partner : public BusinessRelations
{
public:
    Partner(const string &nm, const string &rl, const string &nat, char ltr, int pos)
        : Character(nm, rl, nat, ltr, pos), Suspect(nm, rl, nat, ltr, pos), BusinessRelations(nm, rl, nat, ltr, pos) {}
};

// Class Begin: PA
// virtual inheritance utilized to solve diamond problem from Suspect
class PA : public BusinessRelations, public CloseRelations
{
public:
    PA(const string &nm, const string &nat, char ltr, int pos)
        : Character(nm, "PA", nat, ltr, pos), Suspect(nm, "PA", nat, ltr, pos),
          BusinessRelations(nm, "PA", nat, ltr, pos), CloseRelations(nm, "PA", nat, ltr, pos) {}
    bool canIntvw(int cred) const { return cred >= 35; }
};

// Class Begin: Child
class Child : public CloseRelations
{
public:
    Child(const string &nm, const string &nat, char ltr, int pos)
        : Character(nm, "Child", nat, ltr, pos), Suspect(nm, "Child", nat, ltr, pos), CloseRelations(nm, "Child", nat, ltr, pos) {}
};

// Class Begin: Cook
class Cook : public HouseHelp
{
public:
    Cook(const string &nm, const string &nat, char ltr, int pos)
        : Character(nm, "Cook", nat, ltr, pos), Suspect(nm, "Cook", nat, ltr, pos), HouseHelp(nm, "Cook", nat, ltr, pos) {}
};

// Class Begin: Guard
class Guard : public HouseHelp
{
public:
    Guard(const string &nm, const string &nat, char ltr, int pos)
        : Character(nm, "Guard", nat, ltr, pos), Suspect(nm, "Guard", nat, ltr, pos), HouseHelp(nm, "Guard", nat, ltr, pos) {}
};

// Class Begin: Servant
class Servant : public HouseHelp
{
public:
    Servant(const string &nm, const string &nat, char ltr, int pos)
        : Character(nm, "Servant", nat, ltr, pos), Suspect(nm, "Servant", nat, ltr, pos), HouseHelp(nm, "Servant", nat, ltr, pos) {}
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
// Class Begin: GameEngine
class GameEngine
{
private:
    static GameEngine *instance;
    // Composition: GameEngine owns Detective, Cottage, and Scrabble objects completely
    Detective *detective;
    Cottage *cottage;
    Scrabble *scrabble;
    Character *chars[8];
    // Association: GameEngine utilizes LeaderBoard to read/save scores without owning it
    LeaderBoard board;
    GameState state;
    int maxTurns, startCred, turnPen, wordPen, profIdx;
    string culpRole, targetW1, targetW2;
    bool wordsSolved;

    GameEngine();
    void ldRules();
    void startNewGame();
    void playGame();
    void visitLocation();
    void interviewPerson();
    void formWords();
    void accuseSuspect();
    void ldData();
    void finishGame(bool won);
    bool chkEnd() const { return detective->getCred() <= 0 || detective->getTurns() >= maxTurns; }
    void printFile(const string &path) const;
    void pushClue(const Clue &cl);
    Character *mkChar(const string &nm, const string &rl, const string &nat, char ltr, int pos);
    friend class Character;

public:
    static GameEngine &getInstance();
    static void release();
    ~GameEngine();
    void run();
};
#endif
