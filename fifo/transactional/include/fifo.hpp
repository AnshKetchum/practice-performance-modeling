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

template <class T>
class FifoQueue : sc_module {
    public: 
        int queue_size; 
        int current_queue_size;
        std::vector<T> data; // Data to transfer

        // Receive transactions from the user (enqueue op)
        tlm_utils::simple_target_socket<FifoQueue<T>> receiver_socket;

        // Send data to the user (dequeue op)
        tlm_utils::simple_target_socket<FifoQueue<T>> sender_socket;

        // Constructor with parameter
        FifoQueue(sc_module_name name, int q_size = 16)
            : sc_module(name),
            queue_size(q_size),
            current_queue_size(0),
            receiver_socket("receiver_socket"),
            sender_socket("sender_socket") 
        {
            static_assert(std::is_trivially_copyable<T>::value,
                "FifoQueue<T> requires trivially copyable data types.");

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
            T* payload_data = reinterpret_cast<T*>(trans.get_data_ptr());
            data[current_queue_size] = *payload_data;
            current_queue_size++;

            std::cout << "[TLM Fifo Queue] Enqueueing: " << *payload_data << " at " << sc_time_stamp() << std::endl;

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
            T data_to_dequeue = data[current_queue_size - 1];
            current_queue_size -= 1;

            // Update transaction payload
            T* out_ptr = reinterpret_cast<T*>(trans.get_data_ptr());
            *out_ptr = data_to_dequeue;


            std::cout << "[TLM Fifo Queue] Dequeued: " << data_to_dequeue  << " at " << sc_time_stamp() << std::endl;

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