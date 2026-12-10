#include "game.h"

constexpr auto CH_BACK = "BACK";
constexpr auto CH_FREE = "FREE";
constexpr auto CH_GIVE = "STORE";
constexpr auto CH_TAKE = "REMOVE";

bool SetFree(std::string name)
{
    std::string choice = "";

    if (name != "")
    {
        /*
            Format name like a command:
            Uncolorized in uppercase.
        // */
        name = name.substr(5, name.length() - 9);
        toupper(name);

        std::cout << "Are you sure?" << std::endl;
        std::cout << "Type " << name << " to set this pokémon free forever." << std::endl;
        std::cout << "Anything else will cancel this." << std::endl;
        std::getline(std::cin, choice);

        toupper(choice);
        std::cout << std::endl;
        return choice == name;
    }
    return false;
}

bool Game::ManageParty(bool boxes)
{
    /*
        This can be hard to follow because
        we set the selected member to "#0"
        when it is none, but the party member
        array is 0-indexed.
    // */

    std::string choice = "";

    if (boxes || pPartySize > 1)
    {
        if (selectedMember == 0)
        {
            std::cout << "Type a pokémon slot's number to select it." << std::endl;
        }
        else
        {
            std::cout << "Slot #" << selectedMember << " (";
            if (boxes)
            {
                std::cout << storedParty[selectedMember - 1]->GetNickname();
            }
            else
            {
                std::cout << party[selectedMember - 1]->GetNickname();
            }
            std::cout << ") is selected." << std::endl;
            std::cout << "Type another slot's number to swap places." << std::endl;

            if (boxes)
            {
                std::cout << "Type " << CH_TAKE << " to withdraw them from storage." << std::endl;
            }
            else
            {
                std::cout << "Type " << CH_GIVE << " to deposit them into storage." << std::endl;
            }

            std::cout << "Type " << CH_FREE << " to set this pokémon free." << std::endl;
        }
        std::cout << "Type " << CH_BACK << " to end." << std::endl;
        std::getline(std::cin, choice);
        std::cout << std::endl;
        toupper(choice);
    }
    else
    {
        choice = CH_BACK;
    }

    if (choice == CH_BACK)
    {
        return false;
    }
    if (selectedMember)
    {
        if (choice == CH_GIVE)
        {
            if (pPartySize <= 1)
            {
                std::cout << "You can't deposit your last pokémon!" << std::endl << std::endl;
            }
            else
            {
                if (pStoredPartySize >= MAX_PC_MON)
                {
                    std::cout << "All of your storage space is already in use!" << std::endl << std::endl;
                }
                else
                {
                    for (auto s = 0; s < MAX_PC_MON; s++)
                    {
                        if (storedParty[s] == nullptr)
                        {
                            // Copy to box
                            storedParty[s] = party[selectedMember - 1];
                            pStoredPartySize++;

                            // Remove from party
                            party[selectedMember - 1] = nullptr;
                            --pPartySize;
                            selectedMember = 0;
                            std::cout << "Stored " << storedParty[s]->GetNickname() << "!" << std::endl << std::endl;

                            // Break the loop
                            break;
                        }
                    }
                }
            }
            return true;
        }

        if (choice == CH_TAKE)
        {
            if (pPartySize >= PARTYSIZE)
            {
                std::cout << "Your party is already full!" << std::endl << std::endl;
            }
            else
            {
                for (auto s = 0; s < PARTYSIZE; s++)
                {
                    if (party[s] == nullptr)
                    {
                        // Copy to party
                        party[s] = storedParty[selectedMember - 1];
                        pPartySize++;

                        // Remove from box
                        storedParty[selectedMember - 1] = nullptr;
                        --pStoredPartySize;
                        selectedMember = 0;
                        std::cout << party[s]->GetNickname() << " has joined the party!" << std::endl << std::endl;

                        // Break the loop
                        break;
                    }
                }
            }
            return true;
        }
    
        if (choice == CH_FREE)
        {
            if(!boxes && pPartySize <= 1)
            {
                std::cout << "You can't set your last pokémon free!" << std::endl << std::endl;
                selectedMember = 0;
                return true;
            }
        
            std::string fname = party[selectedMember - 1]->GetNickname();
            if (boxes)
            {
                fname = storedParty[selectedMember - 1]->GetNickname();
            }

            if (SetFree(fname))
            {
                std::cout << "You set " << fname << " free!" << std::endl << std::endl;

                if (boxes)
                {
                    storedParty[selectedMember - 1] = nullptr;
                    --pStoredPartySize;
                }
                else
                {
                    party[selectedMember - 1] = nullptr;
                    --pPartySize;
                }
                selectedMember = 0;
                return true;
            }
        }
    }

    /* Convert choice to int. */
    int iChoice = atoi(choice.c_str());
    /* Words convert to a 0, and only slot numbers are valid.*/

    auto max = PARTYSIZE;
    if (boxes)
    {
        max = MAX_PC_MON;
    }
    if ((iChoice > 0) && (iChoice <= max))
    {
        if (selectedMember == 0)
        {
            // Select Member
            selectedMember = iChoice;
        }
        else
        {
            if (iChoice != selectedMember)
            {
                /* Match 1-6 with 0-5 */
                --selectedMember;
                --iChoice;

                if (boxes)
                {
                    PartyMember* oldslot = storedParty[iChoice];
                    storedParty[iChoice] = storedParty[selectedMember];
                    storedParty[selectedMember] = oldslot;
                }
                else
                {
                    PartyMember* oldslot = party[iChoice];
                    party[iChoice] = party[selectedMember];
                    party[selectedMember] = oldslot;
                }
            }
            selectedMember = 0;
        }
    }
    return true;
}
