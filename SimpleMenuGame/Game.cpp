#include "game.h"
#include "text.h"
#include "battle.h"

/*
    TODO: Separate the engine from the UI for easier adaptation
        to any future UI.
//*/

constexpr auto CURRENCY_PFIX = "$";
constexpr auto CURRENCY_SFIX = "";
std::string Money(int money)
{
    return CURRENCY_PFIX + std::to_string(int(money)) + CURRENCY_SFIX;
}

Game::Game()
{
    firstBoot = true;
    Room = START_ROOM;
    OldRoom = Room;
    saveXML= "";
    altXML = "";
    Choice = "";
    pMoney = 0;
    pPartySize = 0;
    combatSys = new CombatSys(this);
    for (auto m = 0; m < PARTYSIZE; m++)
    {
        party[m] = nullptr;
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
        room = START_ROOM;
        ResetGame();
        return;
    }

    if (Room != "Battle")
        OldRoom = Room;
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
    AddRoom(ERROR_ROOM, "That command was not valid. Try again.");
    AddRoom("RESTART", "The game restarts instead of showing this.");

    /* Read the file to find the room. */
    readFile = ReadFile(firstBoot);
    if (!readFile)
        AddRoom(Room, "You in a void. No file was loaded. Please QUIT.", true);

    /* Rooms below here can be overridden. */
    AddRoom("YE FLASK", "You can't get ye FLASK!");
    AddRoom("Help", "You can type HELP for this message, RESTART to restart, and QUIT to quit.");
    AddRoom("Battle", "You are in a battle. You can ATTACK, use an item from the BAG, or RUN.", true);
    AddRoom("GameOver", "Sorry, but your adventure has ended. Please RESTART, LOAD, or QUIT.", true);
    /* This room is meant to be customized. */
    AddRoom("Summary", "This game is running under the Simple Menu Game engine.", true);
    AddRoom(SAVES_ROOM, "This game has been saved!");
    AddRoom(PARTY_ROOM, "It's dangerous to go alone! Take a party.");
    AddRoom(LOADG_ROOM, "Moved to saved room."); // This will not be seen.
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
    AddMoney(3000);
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

    for (auto m = 0; m < PARTYSIZE; m++)
    {
        if (!party[m])
        {
            party[m] = member;
            party[m]->SetHP(Hp);
            pPartySize = m + 1;
            return m;
        }
        // TODO: Pokemon Boxes
    }
    return 0;
    /*
        Reusing 0 for errors is okay, because you
        can (almost) never have an empty party.
    // */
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

/* Find the room that matches what was chosen. */
void Game::ChooseRoom(std::string key)
{
    if (key != "")
    {
        if (choiceMap.find(key) != choiceMap.end())
        {
            SetRoom(choiceMap.find(key)->second);
        }
        else
        {
            if (!combatSys->InBattle())
            {
                SetRoom(ERROR_ROOM);
            }
        }
    }
}

/* Check the existence of a game var. */
bool Game::FindGameVar(std::string key)
{
    if((key == "MONEY") ||
        (key == "PARTYSIZE") ||
        (key == "ENGINE_V"))
    {
        return true;
    }
    return Vars.find(key) != Vars.end();
}

/* Read a game var. */
std::string Game::LoadGameVar(std::string key, bool second)
{
    if(key == "MONEY")
    {
        return Money(pMoney);
    }
    if(key == "PARTYSIZE")
    {
        return std::to_string(pPartySize);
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
            Inventory.find(item)->second += count;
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
    if (key == "Battle")
        return !combatSys->BattleTurn();

    if (key == PARTY_ROOM)
    {
        return PartySummary();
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
            SetRoom("Summary");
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

bool Game::PartySummary()
{
    if (pPartySize)
    {
        for (auto p = 0; p < pPartySize; p++)
        {
            party[p]->PrintSummary();
        }
    }
    return pPartySize;
}
