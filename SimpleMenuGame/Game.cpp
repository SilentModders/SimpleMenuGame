#include <math.h>
#include "game.h"
#include "battle.h"

std::string FULL_INTRO = std::string("This is a game that you control by typing one word at a time.") +
    "\nTyping a word that you see in all caps will advance the game," +
    "\nYour input is not case-sensitive, however.";

constexpr auto CURRENCY_PFIX = "$";
constexpr auto CURRENCY_SFIX = "";
std::string Money(int money)
{
    return CURRENCY_PFIX + std::to_string(int(money)) + CURRENCY_SFIX;
}

Game::Game()
{
    firstBoot = true;
    Room = INTRO_ROOM;
    OldRoom = START_ROOM;
    saveXML= "";
    altXML = "";
    Choice = "";
    RawChoice = "";
    pMoney = 0;
    pPartySize = 0;
    pStoredPartySize = 0;
    selectedMember = 0;
    combatSys = new CombatSys(this);
    for (auto m = 0; m < PARTYSIZE; m++)
    {
        party[m] = nullptr;
    }
    for (auto s = 0; s < MAX_PC_MON; s++)
    {
        storedParty[s] = nullptr;
    }
}

/* List contents of a std::map */
bool ListMapKeys(std::map<std::string, int>* m)
{
    bool items = false;
    for(std::map<std::string, int>::iterator it = m->begin(); it != m->end(); ++it)
    {
        std::cout << "Key: " << it->first << std::endl;
        std::cout << "Value: " << it->second << std::endl;
        items = true;
    }
    return items;
}
bool ListMapKeys(std::map<std::string, std::string>* m)
{
    const bool LIST_ZEROES = true;

    bool items = false;
    for(std::map<std::string, std::string>::iterator it = m->begin(); it != m->end(); ++it)
    {
        if(it->second != "0" || LIST_ZEROES)
        {
            std::cout << "Key: " << it->first << std::endl;
            std::cout << "Value: " << it->second << std::endl;
            items = true;
        }
    }
    return items;
}

/* The Current Choice */
std::string Game::GetChoice()
{
    return Choice;
}

/* Set the Choice */
void Game::SetChoice(std::string choice)
{
    /*
        The case-sensitive in preserved in case
        we are capturing input for a variable.
    // */
    RawChoice = choice;

    toupper(choice);
    Choice = choice;
}

/* The Current Room */
std::string Game::GetRoom()
{
    return Room;
}

/* Previous Location */
std::string Game::GetLastRoom()
{
    return OldRoom;
}

/* Does this room prohibit normal options? */
bool Game::ChoicesLocked()
{
    return Room == FIGHT_ROOM;
}

int Game::GetMoney()
{
    return pMoney;
}

void Game::ResetGame()
{
    for (auto pk = 0; pk < PARTYSIZE; pk++)
    {
        party[pk] = nullptr;
    }
    for (auto sp = 0; sp < PARTYSIZE; sp++)
    {
        storedParty[sp] = nullptr;
    }
    pPartySize = 0;
    Vars.clear();
    Inventory.clear();
    pMoney = 0;
    firstBoot = true;
    Choice = "";
    Setup();
}

/* Set the player's location and clear old data. */
void Game::SetRoom(std::string room)
{
    firstBoot = false;
    if (room == "RESTART")
    {
        std::cout << std::endl << std::endl;
        Room = START_ROOM;
        ResetGame();
        return;
    }

    /*
        Pause history for rooms that
        have their own menu system.
    // */
    if (!ChoicesLocked())
    {
        OldRoom = Room;
    }
    Room = room;

    /* Reload all commands. */
    roomMap.clear();
    choiceMap.clear();
    Setup();
}

/* Add a Room to the List */
void Game::AddRoom(std::string key, std::string text, bool move)
{
    roomMap.insert(std::pair<std::string, std::pair
        <std::string, bool>>(key, std::make_pair(text, move)));
}

/* Add Option for Player */
void Game::AddChoice(std::string option, std::string room)
{
    if (option != "")
        choiceMap.insert(std::pair<std::string, std::string>(option, LoadString(room, ERROR_ROOM)));
}

/* Add a variable from the game's script. */
void Game::AddGameVar(std::string var, std::string val)
{
    if (var != "")
        Vars.insert(std::pair<std::string, std::string>(var, LoadString(val, "0")));
}

/* Refresh Game State */
bool Game::Setup()
{
    bool readFile = false;

    srand(unsigned(time(NULL))); // Seed the RNG

    /* Create the list of available rooms. */

    /* Rooms in this list cannot be overridden. */
    AddRoom(RSTRT_ROOM, "The game restarts instead of showing this.");
    AddRoom(INTRO_ROOM, FULL_INTRO);

    /* Read the file to find the room. */
    readFile = ReadFile(firstBoot);
    if (!readFile)
        AddRoom(Room, "You in a void. No file was loaded. Please QUIT.", true);

    /* Rooms below here can be overridden. */
    /* For easier progamming, the names of default rooms are near the top of game.h */
    AddRoom(ERROR_ROOM, "That command was not valid. Try again.");
    AddRoom(FLASK_ROOM, "You can't get ye FLASK!");
    AddRoom(GUIDE_ROOM, "You can type HELP for this message, RESTART to restart, and QUIT to quit.");
    AddRoom(FIGHT_ROOM, "You are in a battle. You can ATTACK, use an item from the BAG, or RUN.", true);
    AddRoom(ENDNG_ROOM, "Sorry, but your adventure has ended. Please RESTART, LOAD, or QUIT.", true);
    /* This room is meant to be customized. */
    AddRoom(SUMRY_ROOM, "This game is running under the Simple Menu Game engine.", true);
    AddRoom(SAVES_ROOM, "This game has been saved!");
    AddRoom(PARTY_ROOM, "It's dangerous to go alone! Take a party.");
    AddRoom(PKBOX_ROOM, "Sometimes change is good.");
    AddRoom(STUFF_ROOM, "Is that bag feeling heavy?");
    /* The game will take the player to the room in the save file and not display this. */
    AddRoom(LOADG_ROOM, "Successfully loaded.");
    /* These default choices can be found in Game::ReadFile() from Files.cpp */

    /* Setup the initial player state. */
    if (readFile && firstBoot)
        InitPlayer();

    return readFile;
}

void Game::Pause(int time)
{
    GameSleep(time);
}

/* Setup the initial player state. */
void Game::InitPlayer()
{
    // This is best left to the script.
}

PartyMember* Game::GetPartyMember(int index)
{
    return party[std::clamp(index, 0, PARTYSIZE - 1)];
}

/* Create party member with new stats */
int Game::AddPartyMember(int basetype, int level, int Hp)
{
    PartyMember* member = new PartyMember(this);
    member->Create(basetype, level);
    return(AddPartyMemberFull(member, Hp));
}

/* Add party member with existing stats */
int Game::AddPartyMemberFull(PartyMember* member, int Hp)
{
    if (!member)
    {
        return 0;
    }

    int hitp = Hp;
    if (hitp <= 0)
    {
        hitp = member->GetTotalHP();
    }

    for (auto m = 0; m < PARTYSIZE; m++)
    {
        if (!party[m])
        {
            party[m] = member;
            party[m]->SetHP(hitp);
            pPartySize = m + 1;
            return m;
        }
    }

    for (auto s = 0; s < MAX_PC_MON; s++)
    {
        if (!storedParty[s])
        {
            storedParty[s] = member;
            /*
                The PC heals pokemon, but the
                pokemon box in Let's Go doesn't.
            */
            //storedParty[s]->SetHP(hitp);

            std::cout << "Your " << member->GetNickname() << " was stored in the PC." << std::endl;

            /* Warn players that manage to fill up storage. */
            if(s > MAX_PC_MON * 0.95)
            {
                std::cout << "Storage is " << round(float(s) / MAX_PC_MON * 100) <<
                    "\% full (" << s << "\\" << MAX_PC_MON <<
                    ")! You will not be able to catch many more!" << std::endl;
            }
            pStoredPartySize = s + 1;
            return s + PARTYSIZE;
        }
    }

    std::cout << "You had no way to store it, so you had to set it free!" << std::endl;
    return 0;
}

int Game::AddMoney(int money)
{
    return pMoney += money;
}

CombatSys* Game::GetCombatSys()
{
    return combatSys;
}

encounterData* Game::ReadEncounterZone(std::string key)
{
    if (key != "")
        if (encounterMap.find(key) != encounterMap.end())
            return &encounterMap.find(key)->second;
    return nullptr;
}

/* Set a room to set a variable. */
void Game::AddRoomVar(std::string room, std::string var, std::string val, std::string op)
{
    if (room != "")
        if (var != "")
        {
            roomVars.insert(std::pair<
                std::string, std::pair<
                std::string, std::string>>(room,
                    std::make_pair(var,
                        LoadString(val, "0"))));
            roomOps.insert(std::pair<
                std::string, std::pair<
                std::string, std::string>>(room,
                    std::make_pair(var,
                        LoadString(op, "SET"))));
        }
}

/* Set a room to capture a variable. */
void Game::AddRoomCapture(std::string room, std::string var)
{
    if (room != "")
        if (var != "")
        {
            roomSaves.insert(std::pair<
                std::string, std::string>(room, var));
        }
}

/* Find the room that matches what was chosen. */
void Game::ChooseRoom(std::string key)
{
    if (key != "")
    {
        if (choiceMap.find(key) != choiceMap.end())
        {
            SetRoom(choiceMap.find(key)->second);
        }
        /* The input was not one of the room's choices. */
        else
        {
            /* Make sure it wasn't a battle prompt. */
            if (!combatSys->InBattle())
            {
                /* See if this room was capturing input. */
                if (roomSaves.find(Room) != roomSaves.end())
                {
                    if (Vars.find(roomSaves.find(Room)->second) != Vars.end())
                    {
                        /* Recall Case-sensitive Input */
                        Vars.find(roomSaves.find(Room)->second)->second = RawChoice;
                        SetRoom(Room);
                        return;
                    }
                }
                /* It was none of those. Display the error message. */
                SetRoom(ERROR_ROOM);
            }
        }
    }
}

/* Check the existence of a game var. */
bool Game::FindGameVar(std::string key)
{
    /* Every type name is a variable (to colorize them). */
    for (int t = 0; t < int(Types::NUM_TYPES); t++)
    {
        if (key == GetTypeName(Types(t)))
        {
            return true;
        }
    }

    /* Variables for live game stats. */
    if((key == "MONEY") ||
        (key == "PARTYSIZE") ||
        (key == "AVAILABLEPARTY") ||
        (key == "ENGINE_V"))
    {
        return true;
    }

    return Vars.find(key) != Vars.end();
}

/* Read a game var. */
std::string Game::LoadGameVar(std::string key, bool second)
{
    /* Colorize Type Names */
    for (int t = 0; t < int(Types::NUM_TYPES); t++)
    {
        if (key == GetTypeName(Types(t)))
        {
            return ColoredString(GetTypeName(Types(t)),TypeColor(Types(t)));
        }
    }

    if(key == "MONEY")
    {
        return Money(pMoney);
    }
    if(key == "PARTYSIZE")
    {
        return std::to_string(pPartySize);
    }
    if(key == "AVAILABLEPARTY")
    {
        return std::to_string(pPartySize + pStoredPartySize);
    }
    if(key == "ENGINE_V")
    {
        return GAME_VER;
    }

    if (Vars.find(key) != Vars.end())
        if (second)
            return Vars.find(key)->second;
        else
            return Vars.find(key)->first;
    return "Unknown";
}

/* Replace all variables in a string. */
bool Game::StringVariable(std::string& input)
{
    bool replaced = false;

    size_t position = input.find("$");
    while (position != std::string::npos)
    {
        size_t nlen = input.find("$", position + 1);
        std::string word = input.substr(position, nlen - position + 1);
        if (word.substr(1, word.length() - 2) != "")
        {
            std::string s_var = word.substr(1, word.length() - 2);
            if (FindGameVar(s_var))
            {
                input = ReplaceSubstring(input, word, ColoredString(LoadGameVar(s_var, true), Color::COLOR_WHITE));
                replaced = true;
            }
        }
        position = input.find("$", position + 1);
    }
    return replaced;
}

/* Check the Inventory. */
bool Game::FindInventoryItem(std::string key)
{
    return Inventory.find(key) != Inventory.end();
}

/* List the Inventory. */
bool Game::ListInventory()
{
    bool items = false;
    for(std::map<std::string, int>::iterator it = Inventory.begin(); it != Inventory.end(); ++it)
    {
        std::cout << it->first;
        std::cout << " x" << it->second << std::endl;
        items = true;
    }
    if (!items)
    {
        std::cout << "You're not carrying anything!" << std::endl;
    }
    return items;
}

/* Add an item to the inventory. */
bool Game::AddInventoryItem(std::string item, int count)
{
    if (item != "")
    {
        if (Inventory.find(item) != Inventory.end())
        {
            Inventory.find(item)->second += count;

            /*
                If a negative number is added, then
                it's time delete this entry from the map.
            // */
            if (Inventory.find(item)->second <= 0)
            {
                Inventory.extract(item);
            }
        }
        else
            Inventory.insert(std::pair<std::string, int>(item, count));
        return true;
    }
    return false;
}
bool Game::RemoveInventoryItem(std::string item, int count)
{
    if (item != "")
        if (Inventory.find(item) != Inventory.end())
        {
            Inventory.find(item)->second -= count;
            if (Inventory.find(item)->second <= 0)
                Inventory.extract(item);
            return true;
        }
    return false;
}

/* List Game Variables */
bool Game::ListVariables()
{
    return ListMapKeys(&Vars);
}

/* Perform Room actions. */
bool Game::RoomFunc(std::string key)
{
    if (key == FIGHT_ROOM)
        return !combatSys->BattleTurn();

    if (key == STUFF_ROOM)
    {
        return ListInventory();
    }

    if (key == PARTY_ROOM)
    {
        return PartySummary();
    }

    if (key == PKBOX_ROOM)
    {
        return BoxSummary();
    }

    if (key == SAVES_ROOM)
    {
        return SaveGame();
    }

    if (key == LOADG_ROOM)
    {
        if (LoadGame())
        {
            std::cout << "Saved game was successfully loaded!" << std::endl << std::endl;
            /* Display the game's summary after loading. */
            SetRoom(SUMRY_ROOM);
            return true;
        }
        std::cout << "Unable to load game!" << std::endl << std::endl;
        SetRoom(GetLastRoom());
        return false;
    }

    if (roomVars.find(key) != roomVars.end())
        if (Vars.find(roomVars.find(key)->second.first) != Vars.end())
        {
            if (roomOps.find(key) != roomVars.end())
            {
                std::string op = roomOps.find(key)->second.second;
                /* ADD */
                if ((op == "+") || (op == "ADD"))
                {
                    Vars.find(roomVars.find(key)->second.first)->second =
                        std::to_string(
                            atoi(Vars.find(roomVars.find(key)->second.first)->second.c_str()) +
                            atoi(roomVars.find(key)->second.second.c_str()));
                    return true;
                }
            }
            /* SET */
            Vars.find(roomVars.find(key)->second.first)->second =
            roomVars.find(key)->second.second;
        }
    return true;
}

/* Get the room's text. */
std::string Game::RoomText(std::string key)
{
    /* Check for a location variable */
    if (key[0] == '$')
    {
        // Trim leading $
        key = key.substr(1, key.length() - 1);
        // Trim trailing $
        if (key[key.length() - 1] == '$')
        {
            key = key.substr(0, key.length() - 1);
        }

        /* Search for variable */
        if (FindGameVar(key))
        {
            key = LoadString(LoadGameVar(key, true), key);
        }
        SetRoom(key);
    }

    if (roomMap.find(key) != roomMap.end())
    {
        RoomFunc(key);
        return roomMap.find(GetRoom())->second.first;
    }
    return roomMap.find(ERROR_ROOM)->second.first;
}

/* Is this an auto-exit room? */
bool Game::AutoRoom(std::string key)
{
    if (!roomMap.find(key)->second.second)
    {
        Choice = "BACK";
        return true;
    }
    return false;
}

int Game::PartySummary()
{
    if (pPartySize)
    {
        bool stay = true;
        while (stay)
        {
            for (auto p = 0; p < PARTYSIZE; p++)
            {
                if (party[p])
                {
                    std::cout << p + 1 << ") ";
                    party[p]->PrintSummary();
                }
            }
            stay = ManageParty();
        }
        selectedMember = 0;
    }
    return pPartySize;
}

int Game::BoxSummary()
{
    if (pStoredPartySize)
    {
        bool stay = true;
        while (stay)
        {
            for (auto p = 0; p < MAX_PC_MON; p++)
            {
                if (storedParty[p])
                {
                    std::cout << p + 1 << ") ";
                    storedParty[p]->PrintSummary(true);
                }
            }
            stay = ManageParty(true);
        }
        selectedMember = 0;
    }
    return pStoredPartySize;
}
