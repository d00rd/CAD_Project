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
        int userCount = default(5);

        @display("bgb=350,256");
    submodules:
        embbScheduler: Scheduler {
            gateSize = parent.userCount;
            @display("p=48,78");
        }
        urllcScheduler: Scheduler {
            gateSize = parent.userCount;
            @display("p=48,166");
        }
        sink: Sink {
            gateSize = 2 * parent.userCount;
            @display("p=300,133");
        }
        user[userCount]: User;
    connections allowunconnected:
        for i=0..userCount - 1 {
            embbScheduler.txScheduling[i] --> user[i].rxEmbbScheduling;
            urllcScheduler.txScheduling[i] --> user[i].rxUrllcScheduling;
            user[i].txEmbbPackets --> sink.rxPackets[2 * i];
            user[i].txUrllcPackets --> sink.rxPackets[2 * i + 1];
            user[i].txEmbbInfo --> embbScheduler.rxInfo[i];
            user[i].txUrllcInfo --> urllcScheduler.rxInfo[i];
        }
}
