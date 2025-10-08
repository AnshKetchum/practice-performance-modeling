#include <systemc>
#include <tlm>
#include <tlm_utils/simple_initiator_socket.h>
#include <tlm_utils/simple_target_socket.h>
#include <iostream>

using namespace sc_core;
using namespace sc_dt;
using namespace std;

struct Memory : sc_module {
    tlm_utils::simple_target_socket<Memory> socket;
    enum { SIZE = 256 };
    unsigned char mem[SIZE];

    SC_CTOR(Memory) : socket("socket") {
        socket.register_b_transport(this, &Memory::b_transport);
        for (int i = 0; i < SIZE; ++i) mem[i] = 0;
    }

    void b_transport(tlm::tlm_generic_payload& trans, sc_time& delay) {
        sc_dt::uint64 addr = trans.get_address();
        unsigned char* ptr = trans.get_data_ptr();
        unsigned int len = trans.get_data_length();

        if (addr + len > SIZE) {
            trans.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
            return;
        }

        if (trans.is_write()) {
            memcpy(&mem[addr], ptr, len);
        } else if (trans.is_read()) {
            memcpy(ptr, &mem[addr], len);
        }

        delay += sc_time(10, SC_NS); // Model latency
        trans.set_response_status(tlm::TLM_OK_RESPONSE);
    }
};

struct CPU : sc_module {
    tlm_utils::simple_initiator_socket<CPU> socket;

    SC_CTOR(CPU) : socket("socket") {
        SC_THREAD(run);
    }

    void run() {
        tlm::tlm_generic_payload trans;
        sc_time delay = SC_ZERO_TIME;

        // Example: write 0xAB to address 0x10
        unsigned char data = 0xAB;
        trans.set_command(tlm::TLM_WRITE_COMMAND);
        trans.set_address(0x10);
        trans.set_data_ptr(&data);
        trans.set_data_length(1);

        socket->b_transport(trans, delay);
        wait(delay);  // advance simulation time by the annotated delay
        cout << "Write completed at " << sc_time_stamp() << endl;

        // Example: read from 0x10
        unsigned char read_val;
        trans.set_command(tlm::TLM_READ_COMMAND);
        trans.set_address(0x10);
        trans.set_data_ptr(&read_val);

        delay = SC_ZERO_TIME;
        socket->b_transport(trans, delay);
        wait(delay);  // advance simulation time by the annotated delay
        cout << "Read value = " << std::hex << (int)read_val
             << " at " << sc_time_stamp() << endl;
    }
};

SC_MODULE(Top) {
    CPU cpu;
    Memory mem;

    SC_CTOR(Top) : cpu("cpu"), mem("mem") {
        cpu.socket.bind(mem.socket);
    }
};

int sc_main(int argc, char* argv[]) {
    Top top("top");
    sc_start();
    return 0;
}
