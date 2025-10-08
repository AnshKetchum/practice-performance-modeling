#include <systemc>
#include <tlm>
#include <tlm_utils/simple_initiator_socket.h>
#include <tlm_utils/simple_target_socket.h>
#include <iostream>
#include <vector>

using namespace sc_core;
using namespace sc_dt;
using namespace std;

using data_type = unsigned char*;

class FifoQueue : sc_module {
    public: 
        int queue_size; 
        int current_queue_size;
        std::vector<data_type> data; // Data to transfer

        // Receive transactions from the user (enqueue op)
        tlm_utils::simple_target_socket<FifoQueue> receiver_socket;

        // Send data to the user (dequeue op)
        tlm_utils::simple_target_socket<FifoQueue> sender_socket;

        // Constructor with parameter
        FifoQueue(sc_module_name name, int q_size = 16)
            : sc_module(name),
            queue_size(q_size),
            current_queue_size(0),
            receiver_socket("receiver_socket"),
            sender_socket("sender_socket") 
        {
            data.resize(queue_size);

            receiver_socket.register_b_transport(this, &FifoQueue::receiver_b_transport);
            sender_socket.register_b_transport(this, &FifoQueue::sender_b_transport);
        }

        inline int total_size()  { return this->queue_size; }
        inline int size() { return this->current_queue_size; }

        void receiver_b_transport(tlm::tlm_generic_payload& trans, sc_time& delay) {
            // Gather data to enqueue

            if(this->current_queue_size >= this->queue_size) {
                trans.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
                return; 
            }

            // Make a copy of the data
            unsigned char val = *(trans.get_data_ptr());
            data[current_queue_size] = new unsigned char(val);
            current_queue_size += 1;

            std::cout << "[TLM Fifo Queue] Enqueueing: " << (int)val << " at " << sc_time_stamp() << std::endl;

            // Complete transaction
            delay += sc_time(10, SC_NS); // Model latency
            trans.set_response_status(tlm::TLM_OK_RESPONSE);
        }

        void sender_b_transport(tlm::tlm_generic_payload& trans, sc_time& delay) {

            if(current_queue_size == 0) {
                trans.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
                return; 
            }


            // Gather data to enqueue
            unsigned char* data_to_dequeue = data[current_queue_size - 1];
            current_queue_size -= 1;

            // Update transaction payload
            unsigned char* transaction_data = trans.get_data_ptr();
            *transaction_data = *data_to_dequeue;

            std::cout << "[TLM Fifo Queue] Dequeued: " << (int)(*data_to_dequeue) << " at " << sc_time_stamp() << std::endl;

            delete data_to_dequeue;
            // Complete transaction
            delay += sc_time(10, SC_NS); // Model latency
            trans.set_response_status(tlm::TLM_OK_RESPONSE);
        }

        void print() {
            std::cout << "[TLM Fifo Queue] Size: " << queue_size << std::endl;
            for(int i = 0; i < queue_size; i++) {
                std::cout << *data[i] << " ";
            }
            std::cout << std::endl;
        }

};