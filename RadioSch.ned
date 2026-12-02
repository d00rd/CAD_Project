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
import User;
import Sink;
import Scheduler;

network RadioSch2
{
    parameters:
        int embbUsersCount;
        int urllcUsersCount;
//= default(3);

        @display("bgb=350,256");
    submodules:
        scheduler: Scheduler {
            gateSize = parent.embbUsersCount;
            @display("p=48,117");
        }
        sink: Sink {
            gateSize = parent.embbUsersCount + parent.urllcUsersCount;
            @display("p=300,133");
        }
        embbUser[embbUsersCount]: User {
            trafficClass = "eMBB";
        }
        urllcUser[urllcUsersCount]: User {
            trafficClass = "URLLC";
        }
    connections allowunconnected:
        for i=0..embbUsersCount - 1 {
            scheduler.txScheduling[i] --> embbUser[i].rxScheduling;
            embbUser[i].txPackets --> sink.rxPackets[i];
            embbUser[i].txInfo --> scheduler.rxInfo[i];

        }
        for i=0..urllcUsersCount - 1 {
            urllcUser[i].txPackets --> sink.rxPackets[embbUsersCount + i];
        }
}
