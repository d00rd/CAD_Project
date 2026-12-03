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

Define_Module(Scheduler);

Scheduler::Scheduler()
{
    selfMsg = nullptr;
    NrUsers = 0;
    NrOfChannels = 0;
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

    if (NrUsers <= 0)
        throw cRuntimeError("Scheduler requires at least one user");
    if (NrOfChannels <= 0)
        throw cRuntimeError("numberOfChannels must be greater than zero");

    queueLengths.assign(NrUsers, 0);
    allocatedBlocks.assign(NrUsers, 0);

    //priorityValues(NrUsers, PriorityType::Medium)
    const PriorityType priorityValues[] = {
        PriorityType::Low,
        PriorityType::Medium,
        PriorityType::High
    };
    priorityTypes.resize(NrUsers);
    for (int user = 0; user < NrUsers; ++user)
        priorityTypes[user] = priorityValues[user % 3];

    lastServedAt.assign(NrUsers, SIMTIME_ZERO);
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

double Scheduler::roundRobinPriorityForUser(int user) const
{
    return (simTime() - lastServedAt[user]).dbl();
}

double Scheduler::weightedRoundRobinPriorityForUser(int user) const
{
    const simtime_t weightedElapsed = (simTime() - lastServedAt[user]) *
            priorityWeightForUser(user);
    return weightedElapsed.dbl();
}

double Scheduler::opportunisticPriorityForUser(int user) const
{
    return priorityWeightForUser(user);
}

void Scheduler::runAuction(PriorityFunction priorityFunction)
{
    allocatedBlocks.assign(NrUsers, 0);

    for (int channel = 0; channel < NrOfChannels; channel++) {
        int winningUser = -1;
        double winningPriority = 0.0;

        for (int offset = 0; offset < NrUsers; offset++) {
            const int user = (nextUser + offset) % NrUsers;
            if (queueLengths[user] <= 0)
                continue;

            const double priority = (this->*priorityFunction)(user);
            const bool isBetter =  priority > winningPriority;

            if (isBetter) {
                winningUser = user;
                winningPriority = priority;
            }
        }

        if (winningUser == -1)
            break;

        queueLengths[winningUser]--;
        allocatedBlocks[winningUser]++;
        nextUser = (winningUser + 1) % NrUsers;
        lastServedAt[winningUser] = simTime();
    }
}

void Scheduler::handleMessage(cMessage *msg)
{
    if (msg == selfMsg) {
        runAuction(&Scheduler::weightedRoundRobinPriorityForUser);

        for (int user = 0; user < NrUsers; user++) {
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
        queueLengths[user] = static_cast<int>(msg->par("ql_info").longValue());
        delete msg;
        return;
    }

    throw cRuntimeError("Scheduler received unexpected message '%s'", msg->getName());
}
