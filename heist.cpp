#include "heist.h"
 GameEngine *GameEngine::instance = 0;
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

// private constructor utilized by Singleton GameEngine
GameEngine::GameEngine() : detective(0), cottage(0), scrabble(0), state(Menu), maxTurns(25),
                           startCred(100), turnPen(5), wordPen(10), profIdx(0), wordsSolved(false)
{
    for (int i = 0; i < 8; i++)
        chars[i] = 0;
    srand((unsigned int)time(0));
}

GameEngine &GameEngine::getInstance()
{
    if (!instance)
        instance = new GameEngine();
    return *instance;
}
void GameEngine::release()
{
    delete instance;
    instance = 0;
}

// destructor utilized to free composed game objects and character pointers
GameEngine::~GameEngine()
{
    delete detective;
    delete cottage;
    delete scrabble;
    for (int i = 0; i < 8; i++)
    {
        delete chars[i];
        chars[i] = 0;
    }
}

// prints about.txt or rules.txt
void GameEngine::printFile(const string &path) const
{
    ifstream f(path.c_str());
    if (!f)
        throw GameException("HEIST ERROR: " + path + " is missing.");
    string ln;
    while (getline(f, ln))
        cout << ln << '\n';
}

// parses rules.txt settings with safe fallback defaults
void GameEngine::ldRules()
{
    ifstream f("rules.txt");
    if (!f)
    {
        maxTurns = 25;
        startCred = 100;
        turnPen = 5;
        wordPen = 10;
        return;
    }
    string ln;
    while (getline(f, ln))
    {
        int eq = (int)ln.find('=');
        if (eq == (int)string::npos)
            continue;
        string k = ln.substr(0, eq), v = ln.substr(eq + 1);
        while (!k.empty() && k.back() == ' ')
            k.pop_back();
        while (!v.empty() && v.front() == ' ')
            v.erase(0, 1);
        if (k == "Max_Turns")
            maxTurns = atoi(v.c_str());
        else if (k == "Starting_Credibility")
            startCred = atoi(v.c_str());
        else if (k == "Every_Wrong_Turn")
            turnPen = abs(atoi(v.c_str()));
        else if (k == "Every_Wrong_Word")
            wordPen = abs(atoi(v.c_str()));
    }
}

// instantiates matching derived Character class based on role
Character *GameEngine::mkChar(const string &nm, const string &rl, const string &nat, char ltr, int pos)
{
    if (rl == "Victim")
        return new Victim(nm, nat, ltr, pos);
    if (rl == "Cook")
        return new Cook(nm, nat, ltr, pos);
    if (rl == "Guard")
        return new Guard(nm, nat, ltr, pos);
    if (rl == "Servant")
        return new Servant(nm, nat, ltr, pos);
    if (rl == "Child")
        return new Child(nm, nat, ltr, pos);
    if (rl == "Partner 1" || rl == "Partner 2")
        return new Partner(nm, rl, nat, ltr, pos);
    if (rl == "PA")
        return new PA(nm, nat, ltr, pos);
    throw GameException("HEIST ERROR: Unknown role in characters.txt.");
}

// loads culprit profile from clue.txt, 8 people from characters.txt, and 7 rooms from locations.txt
void GameEngine::ldData()
{
    ifstream f1("clue.txt");
    if (!f1)
        throw GameException("HEIST ERROR: clue.txt is missing.");
    string ln, flds[12];
    int row = 0, cnt = 0, col = getProfCol(profIdx);
    while (getline(f1, ln))
    {
        if (ln.empty() || splitLn(ln, flds, 3) < 3)
            continue;
        if (flds[0] == "Culprit_Role")
            continue;
        if (row++ == profIdx)
        {
            culpRole = flds[0];
            targetW1 = flds[1];
            targetW2 = flds[2];
            break;
        }
    }
    if (culpRole.empty())
        throw GameException("HEIST ERROR: Profile missing in clue.txt.");

    ifstream f2("characters.txt");
    if (!f2)
        throw GameException("HEIST ERROR: characters.txt is missing.");
    while (getline(f2, ln) && cnt < 8)
    {
        if (ln.empty() || splitLn(ln, flds, 12) < 11 || flds[0] == "Name")
            continue;
        chars[cnt] = mkChar(flds[0], flds[1], flds[2], flds[col][0], atoi(flds[3].c_str()));
        if (flds[1] == culpRole)
            chars[cnt]->setCulprit(true);
        cnt++;
    }
    if (cnt != 8)
        throw GameException("HEIST ERROR: characters.txt must have 8 people.");

    ifstream f3("locations.txt");
    if (!f3)
        throw GameException("HEIST ERROR: locations.txt is missing.");
    cnt = 0;
    while (getline(f3, ln) && cnt < 7)
    {
        if (ln.empty() || splitLn(ln, flds, 9) < 9 || flds[0] == "Place")
            continue;
        Location &loc = cottage->getLoc(cnt++);
        loc.locName = flds[0];
        for (int i = 0; i < (int)loc.locName.length(); i++)
            if (loc.locName[i] == '_')
                loc.locName[i] = ' ';
        loc.letterClueLoc = flds[col - 2][0];
        loc.boardPosLoc = atoi(flds[1].c_str());
    }
    if (cnt != 7)
        throw GameException("HEIST ERROR: locations.txt must have 7 places.");
}

// resets objects, validates detective name, and launches game loop
void GameEngine::startNewGame()
{
    delete detective;
    delete cottage;
    delete scrabble;
    detective = 0;
    cottage = 0;
    scrabble = 0;
    for (int i = 0; i < 8; i++)
    {
        delete chars[i];
        chars[i] = 0;
    }

    ldRules();
    string nm;
    cout << "Enter detective name (no spaces; use _ or .): ";
    getline(cin >> ws, nm);
    if (nm.empty() || nm.find(' ') != string::npos)
        throw GameException("HEIST ERROR: Detective name must not be empty or have spaces.");

    detective = new Detective(nm, startCred);
    cottage = new Cottage();
    scrabble = new Scrabble();
    profIdx = rand() % 7;
    ldData();

    state = Playing;
    wordsSolved = false;
    cout << "\nA culprit has been secretly chosen. The game begins!\n";
    playGame();
}

// adds collected clue tile to rack and places it on Scrabble board
void GameEngine::pushClue(const Clue &cl)
{
    detective->getRack().addTile(cl.clueLetter, cl.cluePosition, cl.clueRow);
    scrabble->placeLetter(cl);
    cout << "Letter " << cl.clueLetter << " collected at position " << cl.cluePosition
         << " of Word " << (cl.clueRow == Word1 ? 1 : 2) << ". Placed!\n";
}

// handles room selection and searching
void GameEngine::visitLocation()
{
    cout << "\n--- Location Menu ---\n";
    cottage->displayLocations();
    cout << "Pick location (1-7, 0 back): ";
    int ch;
    cin >> ch;
    if (cin.fail())
    {
        cin.clear();
        cin.ignore(1000, '\n');
        throw GameException("HEIST ERROR: Invalid numeric input.");
    }
    if (ch == 0)
        return;

    Location &loc = cottage->getLoc(ch - 1);
    char ans;
    cout << (loc.locSearchFlag ? loc.locName + " already searched. Search again? (Y/N): "
                               : "You have NOT searched " + loc.locName + " yet. Search? (Y/N): ");
    cin >> ans;
    if (ans != 'Y' && ans != 'y')
        return;

    detective->setTurns(detective->getTurns() + 1);
    if (loc.locSearchFlag)
    {
        cout << "Letter " << loc.letterClueLoc << " at position " << loc.boardPosLoc << " of Word 1.\n";
        return;
    }
    loc.locSearchFlag = true;
    pushClue(Clue(loc.letterClueLoc, loc.boardPosLoc, Word1));
}

// handles character selection and interviewing
void GameEngine::interviewPerson()
{
    cout << "\n--- Character Menu ---\n";
    for (int i = 0; i < 8; i++)
        cout << '[' << i + 1 << "] " << *chars[i] << " - " << (chars[i]->isIntvwDone() ? "Interviewed" : "NOT Interviewed") << '\n';
    cout << "Pick person (1-8, 0 back): ";
    int ch;
    cin >> ch;
    if (cin.fail())
    {
        cin.clear();
        cin.ignore(1000, '\n');
        throw GameException("HEIST ERROR: Invalid numeric input.");
    }
    if (ch == 0)
        return;
    if (ch < 1 || ch > 8)
        throw GameException("HEIST ERROR: Invalid character choice.");

    Character *p = chars[ch - 1];
    if (!p->isIntvwDone() && !p->canIntvw(detective->getCred()))
        throw GameException("HEIST ERROR: Credibility too low to interview " + p->getName() + ".");

    char ans;
    cout << (p->isIntvwDone() ? p->getName() + " already interviewed. Interview again? (Y/N): "
                              : "You have NOT interviewed " + p->getName() + " yet. Interview? (Y/N): ");
    cin >> ans;
    if (ans != 'Y' && ans != 'y')
        return;

    detective->setTurns(detective->getTurns() + 1);
    if (p->isIntvwDone())
    {
        cout << "Letter " << p->getLtr() << " at position " << p->getPos() << " of Word 2.\n";
        return;
    }
    p->setIntvw(true);
    pushClue(Clue(p->getLtr(), p->getPos(), Word2));
}

// lets detective guess both completed words
void GameEngine::formWords()
{
    if (!scrabble->isRowDone(Word1) || !scrabble->isRowDone(Word2))
        throw GameException("HEIST ERROR: Complete both rows before forming words.");
    detective->setTurns(detective->getTurns() + 1);
    while (!chkEnd())
    {
        string w1, w2;
        cout << "Enter Word 1 (7 letters): ";
        cin >> w1;
        cout << "Enter Word 2 (8 letters): ";
        cin >> w2;
        if (upCase(w1) == upCase(targetW1) && upCase(w2) == upCase(targetW2))
        {
            wordsSolved = true;
            string nat = "";
            for (int i = 1; i < 8; i++)
                if (chars[i]->getCulprit())
                    nat = chars[i]->getNat();
            cout << "Solved: " << targetW1 << " + " << targetW2 << " = " << nat << " -> " << culpRole << "!\n";
            return;
        }
        detective->cutCred(wordPen);
        cout << "Wrong words! -" << wordPen << " credibility (Left: " << detective->getCred() << ").\n";
    }
}

// lets detective accuse a suspect after solving both words
void GameEngine::accuseSuspect()
{
    if (!wordsSolved)
        throw GameException("HEIST ERROR: Form both words before accusing a suspect.");
    cout << "\n--- Accuse Suspect ---\n";
    for (int i = 1; i < 8; i++)
        cout << '[' << i << "] " << *chars[i] << '\n';
    cout << "Accuse (1-7, 0 back): ";
    int ch;
    cin >> ch;
    if (cin.fail())
    {
        cin.clear();
        cin.ignore(1000, '\n');
        throw GameException("HEIST ERROR: Invalid numeric input.");
    }
    if (ch == 0)
        return;
    if (ch < 1 || ch > 7)
        throw GameException("HEIST ERROR: Invalid suspect choice.");

    detective->setTurns(detective->getTurns() + 1);
    if (chars[ch]->getCulprit())
        finishGame(true);
    else
    {
        detective->cutCred(turnPen);
        cout << chars[ch]->getName() << " is innocent! -" << turnPen << " credibility.\n";
    }
}

// displays final result, saves score to leaderboard, and returns to menu
void GameEngine::finishGame(bool won)
{
    state = won ? Won : Lost;
    string res = won ? "WIN" : "LOSE", culpInfo = culpRole;
    int tLeft = (maxTurns - detective->getTurns() < 0) ? 0 : maxTurns - detective->getTurns();
    for (int i = 1; i < 8; i++)
        if (chars[i]->getCulprit())
        {
            culpInfo = chars[i]->getRole() + " " + chars[i]->getName();
            break;
        }

    cout << "\n----------------------------------------------\n  "
         << detective->getName() << " " << res << "! | Credibility: " << detective->getCred()
         << " | Turns: " << detective->getTurns() << " | Culprit: " << culpInfo
         << "\n----------------------------------------------\n";
    board.addScore(detective->getName(), res, detective->getCred(), tLeft, culpRole);
    state = Menu;
}

// turn-by-turn investigation menu loop
void GameEngine::playGame()
{
    while (state == Playing)
    {
        cout << "\nCredibility: " << detective->getCred() << " | Turns: " << detective->getTurns() << "/" << maxTurns << "\nRack: ";
        detective->getRack().display();
        cout << "\n--- Game Menu ---\n[1] Visit Location [2] Interview Person [3] View Board [4] Form Word [5] Accuse [6] Quit\nChoice: ";
        int ch;
        cin >> ch;
        try
        {
            if (cin.fail())
            {
                cin.clear();
                cin.ignore(1000, '\n');
                throw GameException("HEIST ERROR: Invalid menu number.");
            }
            if (ch == 1)
                visitLocation();
            else if (ch == 2)
                interviewPerson();
            else if (ch == 3)
                scrabble->display();
            else if (ch == 4)
                formWords();
            else if (ch == 5)
                accuseSuspect();
            else if (ch == 6)
                finishGame(false);
            else
                throw GameException("HEIST ERROR: Invalid Game Menu choice.");
        }
        catch (GameException &err)
        {
            cout << err.what() << " (-" << turnPen << " credibility)\n";
            detective->setTurns(detective->getTurns() + 1);
            detective->cutCred(turnPen);
        }
        if (state == Playing && chkEnd())
            finishGame(false);
    }
}

// main menu loop driven by MenuChoice enum
void GameEngine::run()
{
    while (state != Exit)
    {
        cout << "\n--- THE LOCKER HEIST ---\n[1] New Game [2] LeaderBoard [3] About [4] Rules [5] Exit\nChoice: ";
        int raw;
        cin >> raw;
        if (cin.fail())
        {
            cin.clear();
            cin.ignore(1000, '\n');
            throw GameException("HEIST ERROR: Non-numeric input.");
        }
        MenuChoice ch = static_cast<MenuChoice>(raw);
        if (ch == NewGame)
            startNewGame();
        else if (ch == LeaderScoreBoard)
            board.display();
        else if (ch == About)
            printFile("about.txt");
        else if (ch == Rules)
            printFile("rules.txt");
        else if (ch == ExitGame)
            state = Exit;
        else
            throw GameException("HEIST ERROR: Invalid Main Menu option.");
    }
}
