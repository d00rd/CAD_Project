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

#include "Sink.h"

Define_Module(Sink);

void Sink::initialize()
{
   // lifetimeSignal = registerSignal("lifetime");
}

void Sink::handleMessage(cMessage *msg)
{
    simtime_t lifetime = simTime() - msg->getCreationTime();
    //if (msg->arrivedOn("rxPackets",i)) {
        //do something msg is from user [i]
    //}
    if (msg->hasPar("trafficClass") && msg->hasPar("userId") && msg->hasPar("blockId")) {
        EV << "Received " << msg->getName()
           << " (class=" << msg->par("trafficClass").stringValue()
           << ", user=" << msg->par("userId").longValue()
           << ", block=" << msg->par("blockId").longValue()
           << "), lifetime: " << lifetime << "s" << endl;
    } else {
        EV << "Received " << msg->getName() << ", lifetime: " << lifetime << "s" << endl;
    }
    //  emit(lifetimeSignal, lifetime);
      delete msg;
}
