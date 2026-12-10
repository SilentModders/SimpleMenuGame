#pragma once
#include <algorithm>
#include <map>
#include "text.h"
#include "support.h"
#include "party.h"

constexpr auto PARTYSIZE = 6;

/* How many monsters can be stored in the PC */
constexpr auto MAX_PC_MON = 1500;

/*
	The maxium number of entries
	for a wild encounter area
// */
constexpr auto MAX_WILD = 16;

constexpr auto START_ROOM = "Main";
constexpr auto INTRO_ROOM = "WELCOME";
constexpr auto RSTRT_ROOM = "RESTART";
constexpr auto ERROR_ROOM = "INVALID";
constexpr auto SAVES_ROOM = "SaveGame";
constexpr auto LOADG_ROOM = "LoadGame";
constexpr auto ENDNG_ROOM = "GameOver";
constexpr auto FLASK_ROOM = "YE FLASK";
constexpr auto GUIDE_ROOM = "Help";
constexpr auto PARTY_ROOM = "PARTY";
constexpr auto SUMRY_ROOM = "Summary";
constexpr auto PKBOX_ROOM = "BOX";
constexpr auto STUFF_ROOM = "BAG";
constexpr auto FIGHT_ROOM = "Battle";

struct encounterData
{
	bool trainer = false;
	int reward = 0;
	int enemies[MAX_WILD] ={ 0 };
	int chance[MAX_WILD]  ={ 0 };
	int minLv[MAX_WILD]   ={ 5 };
	int maxLv[MAX_WILD]   ={ 5 };
	int randType[MAX_WILD]={ 0 };
	std::string offset[MAX_WILD] = { "" };
	std::string blackout = ENDNG_ROOM;
};

std::string Money(int money);

class CombatSys;

class Game
{
public:
	Game();

	/* Refresh Game State */
	bool Setup();

	std::string GetChoice();
	void SetChoice(std::string choice);

	std::string GetRoom();

	/* Is this an auto-exit room? */
	bool AutoRoom(std::string key);

	/* Find the room that matches what was chosen. */
	void ChooseRoom(std::string key);

	/* Get the room's text. */
	std::string RoomText(std::string key);

	/* Previous Location */
	std::string GetLastRoom();

	/* Read a game var. */
	std::string LoadGameVar(std::string key, bool second = false);

	/* Replace all variables in a string. */
	bool StringVariable(std::string& input);

	/* Set the player's location and clear old data. */
	void SetRoom(std::string room);

	/* Attempt to load a different file. */
	void InterpretArg(std::string arg);

	void Pause(int time = 1);

	/* Get Party Members. Empty slots are nullptr. */
	PartyMember* GetPartyMember(int index = 0);
	int AddPartyMember(int basetype, int level, int Hp = 0);
	int AddPartyMemberFull(PartyMember* member, int Hp = 0);
	int GetPartySize() { return pPartySize; }

	int AddMoney(int money);

	int GetMoney();

	CombatSys* GetCombatSys();

	encounterData* ReadEncounterZone(std::string key);

	/* Add an item to the inventory. */
	bool AddInventoryItem(std::string item, int count = 1);
	bool RemoveInventoryItem(std::string item, int count = 1);

	/* Check the Inventory. */
	bool FindInventoryItem(std::string key);

	/* List the Inventory. */
	bool ListInventory();

	/* List Game Variables */
	bool ListVariables();

	/* List Party Members */
	int PartySummary();

	/* List Stored Members */
	int BoxSummary();

private:
	/* Alternate Main File */
	std::string altXML;

	/* Alternate Save File */
	std::string saveXML;

	/* The Current Room */
	std::string Room;
	/* The initial vaule determines the entry point for the script. */

	/* The last room is used for rooms that automatically exit. */
	std::string OldRoom;

	/* The Current Command */
	std::string Choice;

	/* The Command with Case */
	std::string RawChoice;

	/* Available Commands */
	std::map<std::string, std::string> choiceMap;

	/* Available Rooms */
	std::map<std::string, std::pair<std::string, bool>> roomMap;

	/* Game has just started or restarted. */
	bool firstBoot;

	/* Game Script Variables */
	std::map<std::string, std::string> Vars;

	/* Rooms which change variables */
	std::map<std::string, std::pair<std::string, std::string>> roomVars;
	/* How rooms change variables */
	std::map<std::string, std::pair<std::string, std::string>> roomOps;

	/* Rooms which capture variables */
	std::map<std::string, std::string> roomSaves;

	/* Encounter Data */
	std::map<std::string, encounterData> encounterMap;

	/* Game Inventory */
	std::map<std::string, int> Inventory;

	/* Player's Money. */
	int pMoney;

	/* How many pokemon are with the player? */
	int pPartySize;

	/* How many pokemon are stored? */
	int pStoredPartySize;

	/* For rearranging the party */
	int selectedMember;

	CombatSys* combatSys;

	/* Stored pokemon */
	PartyMember* storedParty[MAX_PC_MON];

	/* Player's Party */
	PartyMember* party[PARTYSIZE];

	/* Setup the intial player state. */
	void InitPlayer();

	/* Reset Game State */
	void ResetGame();

	/* Add Option for Player */
	void AddChoice(std::string option, std::string room);

	/* Add a Room to the List */
	void AddRoom(std::string key, std::string text, bool move = false);

	/* Add a variable from the game's script. */
	void AddGameVar(std::string var, std::string val);

	/* Set a room to set a variable. */
	void AddRoomVar(std::string room, std::string var, std::string val, std::string op);

	/* Set a room to set a variable. */
	void AddRoomCapture(std::string room, std::string var);

	/* Check the existance of a game var. */
	bool FindGameVar(std::string key);

	/* Perform Room actions. */
	bool RoomFunc(std::string key);

	/* Record Game State. */
	bool SaveGame();

	/* Restore Saved Game */
	bool LoadGame();

	/* Restore Saved Game */
	bool ChoicesLocked();

	/* The XML file is re-read every time a new command is issued. */
	bool ReadFile(bool firstBoot = false);
	bool ReadVarFile(std::string file);
	bool ReadEncounterFile(std::string file);

	bool ManageParty(bool boxes = false);
};
