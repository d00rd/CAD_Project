//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// 
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
// 
// You should have received a copy of the GNU Lesser General Public License
// along with this program.  If not, see http://www.gnu.org/licenses/.
// 

#include "Scheduler.h"

#include <algorithm>

Define_Module(Scheduler);

Scheduler::Scheduler()
{
    selfMsg = nullptr;
    NrUsers = 0;
    NrOfChannels = 0;
    maxChannelsPerUser = 0;
    nextUser = 0;
}

Scheduler::~Scheduler()
{
    cancelAndDelete(selfMsg);
}


void Scheduler::initialize()
{
    NrUsers = par("gateSize").intValue();
    NrOfChannels = par("numberOfChannels").intValue();
    maxChannelsPerUser = par("maxChannelsPerUser").intValue();

    if (NrUsers <= 0)
        throw cRuntimeError("Scheduler requires at least one user");
    if (NrOfChannels <= 0)
        throw cRuntimeError("numberOfChannels must be greater than zero");
    if (maxChannelsPerUser < -1)
        throw cRuntimeError("maxChannelsPerUser must be -1 (unlimited) or greater");

    queueLengths.assign(NrUsers, 0);
    allocatedBlocks.assign(NrUsers, 0);
    priorityTypes.assign(NrUsers, PriorityType::Medium);
    lastServedAt.assign(NrUsers, SIMTIME_ZERO);
    hasBeenServed.assign(NrUsers, false);
    selfMsg = new cMessage("selfMsg");
    scheduleAt(simTime(), selfMsg);
}

PriorityType Scheduler::parsePriorityType(const char *priorityType) const
{
    const std::string type = priorityType;
    if (type == "low")
        return PriorityType::Low;
    if (type == "medium")
        return PriorityType::Medium;
    if (type == "high")
        return PriorityType::High;
    throw cRuntimeError("Unknown priorityType '%s'; expected 'low', 'medium', or 'high'",
                        priorityType);
}

int Scheduler::priorityWeightForUser(int user) const
{
    switch (priorityTypes[user]) {
        case PriorityType::Low: return 1;
        case PriorityType::Medium: return 2;
        case PriorityType::High: return 3;
    }
    throw cRuntimeError("Invalid priority type for user %d", user);
}

Scheduler::Priority Scheduler::roundRobinPriorityForUser(int user) const
{
    return std::make_pair(hasBeenServed[user] ? 1 : 0, lastServedAt[user]);
}

Scheduler::Priority Scheduler::weightedRoundRobinPriorityForUser(int user) const
{
    const simtime_t weightedElapsed = (simTime() - lastServedAt[user]) * priorityWeightForUser(user);
    return std::make_pair(0, -weightedElapsed);
}

Scheduler::Priority Scheduler::opportunisticPriorityForUser(int user) const
{
    return std::make_pair(-priorityWeightForUser(user), SIMTIME_ZERO);
}

void Scheduler::runAuction(PriorityFunction priorityFunction)
{
    std::fill(allocatedBlocks.begin(), allocatedBlocks.end(), 0);

    for (int channel = 0; channel < NrOfChannels; ++channel) {
        int winningUser = -1;
        Priority winningPriority;

        for (int offset = 0; offset < NrUsers; ++offset) {
            const int user = (nextUser + offset) % NrUsers;
            if (queueLengths[user] <= 0 ||
                    (maxChannelsPerUser >= 0 && allocatedBlocks[user] >= maxChannelsPerUser))
                continue;

            const Priority priority = (this->*priorityFunction)(user);
            const bool isBetter = winningUser == -1 || priority < winningPriority;

            if (isBetter) {
                winningUser = user;
                winningPriority = priority;
            }
        }

        if (winningUser == -1)
            break;

        --queueLengths[winningUser];
        ++allocatedBlocks[winningUser];
        nextUser = (winningUser + 1) % NrUsers;
        lastServedAt[winningUser] = simTime();
        hasBeenServed[winningUser] = true;
    }
}

void Scheduler::handleMessage(cMessage *msg)
{
    if (msg == selfMsg) {
        runAuction(&Scheduler::weightedRoundRobinPriorityForUser);

        for (int user = 0; user < NrUsers; ++user) {
            if (allocatedBlocks[user] == 0)
                continue;

            cMessage *cmd = new cMessage("cmd");
            cmd->addPar("nrBlocks");
            cmd->par("nrBlocks").setLongValue(allocatedBlocks[user]);
            send(cmd, "txScheduling", user);
        }
        scheduleAt(simTime() + par("schedulingPeriod").doubleValue(), selfMsg);
        return;
    }

    if (msg->arrivedOn("rxInfo")) {
        const int user = msg->getArrivalGate()->getIndex();
        if (user < 0 || user >= NrUsers) {
            delete msg;
            throw cRuntimeError("Received queue update for invalid user index %d", user);
        }
        queueLengths[user] = std::max(0, static_cast<int>(msg->par("ql_info").longValue()));
        priorityTypes[user] = parsePriorityType(msg->par("priorityType").stringValue());
        delete msg;
        return;
    }

    throw cRuntimeError("Scheduler received unexpected message '%s'", msg->getName());
}
