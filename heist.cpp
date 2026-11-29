#include "heist.h"

// splits pipe separated line into fields
static int splitLn(const string &ln, string flds[], int lim)
{
    int cnt = 0, st = 0;
    for (int i = 0; i <= (int)ln.length() && cnt < lim; i++)
        if (i == (int)ln.length() || ln[i] == '|')
        {
            flds[cnt++] = ln.substr(st, i - st);
            st = i + 1;
        }
    return cnt;
}

// helper utilized to convert word guesses to uppercase
static string upCase(string s)
{
    for (int i = 0; i < (int)s.length(); i++)
        if (s[i] >= 'a' && s[i] <= 'z')
            s[i] = (char)(s[i] - 'a' + 'A');
    return s;
}

// maps profile index (0-6) to characters.txt column
static int getProfCol(int idx)
{
    int cols[7] = {4, 5, 6, 10, 7, 8, 9};
    return (idx >= 0 && idx < 7) ? cols[idx] : 4;
}

// stream operators for Tile, Location, Character, and Scrabble
ostream &operator<<(ostream &out, const Tile &t) { return out << (t.filled ? string("[") + t.tileLetter + "]" : "[ ]"); }
istream &operator>>(istream &in, Tile &t)
{
    in >> t.tileLetter;
    t.filled = (bool)in;
    return in;
}

ostream &operator<<(ostream &out, const Location &loc)
{
    return out << loc.locName << " - " << (loc.locSearchFlag ? "Searched" : "NOT Searched");
}
istream &operator>>(istream &in, Location &loc)
{
    in >> loc.locName >> loc.letterClueLoc >> loc.boardPosLoc;
    loc.locRow = Word1;
    loc.locSearchFlag = false;
    return in;
}
ostream &operator<<(ostream &out, const Character &ch) { return out << ch.characterName << " (" << ch.characterRole << ")"; }
istream &operator>>(istream &in, Character &ch) { return in >> ch.characterName >> ch.characterRole >> ch.nationality; }

// adds a collected tile into rack or throws if full
void TileRack::addTile(char ltr, int pos, WordRow r)
{
    if (count >= 15)
        throw GameException("HEIST ERROR: Tile rack is full.");
    tiles.add(Tile(ltr, true));
    posArr.add(pos);
    rowArr.add(r);
    count++;
}

// removes tile from rack or throws if empty
bool TileRack::rmTile(int pos, WordRow r)
{
    if (count == 0)
        throw GameException("HEIST ERROR: Tile rack is empty.");
    for (int i = 0; i < count; i++)
    {
        if (posArr[i] == pos && rowArr[i] == r)
        {
            tiles.rmAt(i);
            posArr.rmAt(i);
            rowArr.rmAt(i);
            count--;
            return true;
        }
    }
    return false;
}

// displays collected tiles in rack
void TileRack::display() const
{
    if (count == 0)
    {
        cout << "(empty)";
        return;
    }
    for (int i = 0; i < count; i++)
        cout << '[' << tiles[i].tileLetter << "@" << posArr[i] << (rowArr[i] == Word1 ? "-W1" : "-W2") << "] ";
}

// joins rack letters into one string
string TileRack::getLtrs() const
{
    string res = "";
    for (int i = 0; i < count; i++)
        res += tiles[i].tileLetter;
    return res;
}

// constructor utilized to allocate 7 Location pointers on heap
Cottage::Cottage() : LocCache(7)
{
    string nms[7] = {"Bedroom 1", "Bedroom 2", "Study Room", "Garden", "Kitchen", "Dining Room", "Living Room"};
    for (int i = 0; i < 7; i++)
        LocCache.add(new Location(nms[i]));
}

// copy constructor utilized to deep copy Location pointers
Cottage::Cottage(const Cottage &o) : LocCache(o.LocCache.size())
{
    for (int i = 0; i < o.LocCache.size(); i++)
        LocCache.add(new Location(*o.LocCache[i]));
}

// assignment operator utilized for deep copy without leaks
Cottage &Cottage::operator=(const Cottage &o)
{
    if (this != &o)
    {
        for (int i = 0; i < LocCache.size(); i++)
            delete LocCache[i];
        LocCache = DynamicArray<Location *>(o.LocCache.size());
        for (int i = 0; i < o.LocCache.size(); i++)
            LocCache.add(new Location(*o.LocCache[i]));
    }
    return *this;
}

// destructor utilized to delete heap Location pointers
Cottage::~Cottage()
{
    for (int i = 0; i < LocCache.size(); i++)
        delete LocCache[i];
}

// returns location reference or throws out-of-range error
Location &Cottage::getLoc(int idx)
{
    if (idx < 0 || idx >= LocCache.size())
        throw GameException("HEIST ERROR: Invalid location number.");
    return *LocCache[idx];
}

// prints all cottage rooms with search status
void Cottage::displayLocations() const
{
    for (int i = 0; i < LocCache.size(); i++)
        cout << '[' << i + 1 << "] " << *LocCache[i] << '\n';
}

// constructor utilized to set up jagged Scrabble rows (7 and 8 tiles)
Scrabble::Scrabble() : wordOne(7), wordTwo(8)
{
    for (int i = 0; i < 7; i++)
        wordOne.add(Tile());
    for (int i = 0; i < 8; i++)
        wordTwo.add(Tile());
}

// places clue letter at 1-based slot on board
void Scrabble::placeLetter(const Clue &cl)
{
    int len = (cl.clueRow == Word1) ? 7 : 8;
    if (cl.cluePosition < 1 || cl.cluePosition > len)
        throw GameException("HEIST ERROR: Invalid board position.");
    DynamicArray<Tile> &row = (cl.clueRow == Word1) ? wordOne : wordTwo;
    Tile &slot = row[cl.cluePosition - 1];
    if (slot.filled)
    {
        if (slot.tileLetter == cl.clueLetter)
            return;
        throw GameException("HEIST ERROR: That board slot is already filled.");
    }
    slot.tileLetter = cl.clueLetter;
    slot.filled = true;
}

// checks whether all slots in a row are filled
bool Scrabble::isRowDone(WordRow r) const
{
    const DynamicArray<Tile> &t = (r == Word1) ? wordOne : wordTwo;
    for (int i = 0; i < t.size(); i++)
        if (!t[i].filled)
            return false;
    return true;
}

// returns placed letters in a row as string
string Scrabble::getWord(WordRow r) const
{
    const DynamicArray<Tile> &t = (r == Word1) ? wordOne : wordTwo;
    string res = "";
    for (int i = 0; i < t.size(); i++)
        if (t[i].filled)
            res += t[i].tileLetter;
    return res;
}

// outputs both rows of Scrabble board
ostream &operator<<(ostream &out, const Scrabble &brd)
{
    out << "Word 1: ";
    for (int i = 0; i < brd.wordOne.size(); i++)
        out << brd.wordOne[i] << ' ';
    out << (brd.isRowDone(Word1) ? " -> COMPLETE\n" : "\n") << "Word 2: ";
    for (int i = 0; i < brd.wordTwo.size(); i++)
        out << brd.wordTwo[i] << ' ';
    return out << (brd.isRowDone(Word2) ? " -> COMPLETE\n" : "\n");
}

// reads two words into Scrabble board
istream &operator>>(istream &in, Scrabble &brd)
{
    string w1, w2;
    in >> w1 >> w2;
    if (!in || w1.length() != 7 || w2.length() != 8)
    {
        in.setstate(ios::failbit);
        return in;
    }
    brd = Scrabble();
    for (int i = 0; i < 7; i++)
        brd.placeLetter(Clue(w1[i], i + 1, Word1));
    for (int i = 0; i < 8; i++)
        brd.placeLetter(Clue(w2[i], i + 1, Word2));
    return in;
}

// reads and prints scoreBoard.txt
void LeaderBoard::display() const
{
    ifstream f("leader/scoreBoard.txt");
    if (!f)
        throw GameException("HEIST ERROR: leader/scoreBoard.txt not found.");
    string ln;
    while (getline(f, ln))
        cout << ln << '\n';
}

// appends finished game record with current date to scoreBoard.txt
void LeaderBoard::addScore(const string &det, const string &res, int cred, int tLeft, const string &culp)
{
    ofstream f("leader/scoreBoard.txt", ios::app);
    if (!f)
        throw GameException("HEIST ERROR: Unable to write leader/scoreBoard.txt.");
    time_t now = time(0);
    tm *t = localtime(&now);
    string dt = "01-01-26";
    if (t)
    {
        int yr = (t->tm_year + 1900) % 100;
        dt = (t->tm_mday < 10 ? "0" : "") + to_string(t->tm_mday) + "-" + (t->tm_mon + 1 < 10 ? "0" : "") + to_string(t->tm_mon + 1) + "-" + (yr < 10 ? "0" : "") + to_string(yr);
    }
    f << det << "|" << res << "|" << cred << "|" << tLeft << "|" << culp << "|" << dt << '\n';
}
