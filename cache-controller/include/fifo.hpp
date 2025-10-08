#include <iostream>
#include <vector>

class FifoQueue {
    public: 
        int queue_size; 
        int current_queue_size;
        std::vector<int32_t> data; // Data to transfer

        // Request interface - Here we are consumers
        ReadyValidTransaction* input_handshake;

        // Response interface - Here we are producers
        ReadyValidTransaction* output_handshake;

        FifoQueue(): queue_size(0), current_queue_size(0) {}
        FifoQueue(int queue_size, ReadyValidTransaction* input_handshake, ReadyValidTransaction* output_handshake): queue_size(queue_size), current_queue_size(0), input_handshake(input_handshake), output_handshake(output_handshake) {}
        
        inline int size()  { return this->queue_size; }

        void tick() {
            // Handle Dequeue First

            // Set combinational signals
            output_handshake->producer.valid = (current_queue_size > 0);
            input_handshake->consumer.ready = (current_queue_size < queue_size);
            output_handshake->producer.data = (current_queue_size > 0 ? data[current_queue_size - 1] : 0);

            if(output_handshake->fire()) {
                std::cout << "Dequeueing: " << current_queue_size - 1 << " " << data[current_queue_size - 1] << std::endl;
                current_queue_size -= 1;
                data.pop_back();
            }

            // Handle Enqueue 
            if(input_handshake->fire()) {
                std::cout << "Enqueueing: " << current_queue_size + 1 << " " << input_handshake->data() << std::endl;
                current_queue_size += 1;
                data.push_back(input_handshake->data());
            }

        }

        void print() {
            std::cout << "[FifoQueue] Size: " << queue_size << std::endl;
            for(int i = 0; i < queue_size; i++) {
                std::cout << data[i] << " ";
            }
            std::cout << std::endl;
        }

};