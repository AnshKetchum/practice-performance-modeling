#include <iostream>
#include "fifo.hpp"

#include <tlm>
#include <tlm_utils/simple_initiator_socket.h>
#include <tlm_utils/simple_target_socket.h>
#include <iostream>

using namespace sc_core;
using namespace sc_dt;
using namespace std;

// ------------------ Testbench Module ------------------
struct FifoTest : sc_module {
    tlm_utils::simple_initiator_socket<FifoTest> sender_socket;   // For enqueue
    tlm_utils::simple_initiator_socket<FifoTest> receiver_socket; // For dequeue

    SC_CTOR(FifoTest) : sender_socket("sender_socket"), receiver_socket("receiver_socket") {
        SC_THREAD(run);
    }

    void run() {
        sc_time delay;
        const unsigned char vals[] = {0xAA, 0xBB};

        for (unsigned char val : vals) {
            tlm::tlm_generic_payload trans;
            delay = SC_ZERO_TIME;

            trans.set_command(tlm::TLM_WRITE_COMMAND);
            trans.set_address(0);
            trans.set_data_ptr(&val);
            trans.set_data_length(1);

            sender_socket->b_transport(trans, delay);
            wait(delay);
        }

        // Dequeue
        for (int i = 0; i < 2; ++i) {
            unsigned char read_val = 0;
            tlm::tlm_generic_payload trans;
            delay = SC_ZERO_TIME;

            trans.set_command(tlm::TLM_READ_COMMAND);
            trans.set_address(0);
            trans.set_data_ptr(&read_val);
            trans.set_data_length(1);

            receiver_socket->b_transport(trans, delay);
            wait(delay);

            cout << "Dequeued val = " << std::hex << (int)read_val 
                 << " at " << sc_time_stamp() << endl;
        }
    }
};

// ------------------ Top-level ------------------
int sc_main(int argc, char* argv[]) {
    FifoQueue<int> fifo("fifo", 16);
    FifoTest test("test");

    // Bind sockets
    test.sender_socket.bind(fifo.receiver_socket);   // Enqueue
    test.receiver_socket.bind(fifo.sender_socket);   // Dequeue

    sc_start();
    return 0;
}
