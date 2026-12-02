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

#ifndef __SCHED_TST_SCHEDULER_H_
#define __SCHED_TST_SCHEDULER_H_

#include <omnetpp.h>
#include <string>
#include <utility>
#include <vector>

using namespace omnetpp;

enum class PriorityType
{
    Low,
    Medium,
    High
};

class Scheduler : public cSimpleModule
{
public:
    Scheduler();
    ~Scheduler();
private:
    using Priority = std::pair<int, simtime_t>;
    using PriorityFunction = Priority (Scheduler::*)(int) const;

    cMessage *selfMsg;
    int NrUsers;
    int NrOfChannels;
    int maxChannelsPerUser;
    int nextUser;
    std::vector<int> queueLengths;
    std::vector<int> allocatedBlocks;
    std::vector<PriorityType> priorityTypes;
    std::vector<simtime_t> lastServedAt;
    std::vector<bool> hasBeenServed;

    PriorityType parsePriorityType(const char *priorityType) const;
    int priorityWeightForUser(int user) const;
    Priority roundRobinPriorityForUser(int user) const;
    Priority weightedRoundRobinPriorityForUser(int user) const;
    Priority opportunisticPriorityForUser(int user) const;
    void runAuction(PriorityFunction priorityFunction);
protected:
    virtual void initialize();
    virtual void handleMessage(cMessage *msg);
};

#endif
