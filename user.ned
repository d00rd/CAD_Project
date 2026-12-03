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
import MyQ;
import Source;

module User
{
    parameters:
        string priorityType = default("medium");
    	@display("i=block/user");

   // @display("bgb=90,160");

    gates:
        output txEmbbPackets;
        output txUrllcPackets;
        output txEmbbInfo;
        output txUrllcInfo;
        input rxEmbbScheduling;
        input rxUrllcScheduling;

    submodules:
        embbGenerator: Source {
            trafficClass = "eMBB";
        }
        urllcGenerator: Source {
            trafficClass = "URLLC";
        }
        embbQueue: MyQ {
            qlp = 0;
            trafficClass = "eMBB";
            priorityType = parent.priorityType;
        }
        urllcQueue: MyQ {
            qlp = 0;
            trafficClass = "URLLC";
            priorityType = parent.priorityType;
        }

    connections:
        embbGenerator.txPackets --> embbQueue.rxPackets;
        urllcGenerator.txPackets --> urllcQueue.rxPackets;
        rxEmbbScheduling --> embbQueue.rxScheduling;
        rxUrllcScheduling --> urllcQueue.rxScheduling;
        embbQueue.txPackets --> txEmbbPackets;
        urllcQueue.txPackets --> txUrllcPackets;
        embbQueue.txInfo --> txEmbbInfo;
        urllcQueue.txInfo --> txUrllcInfo;
}
