#include <iostream>
#include "transaction.hpp"
#include "fifo.hpp"
using namespace std;
using pib = pair<int32_t, bool>;

struct Response {
    int32_t data;
    bool valid;
};

Response make_struct(int32_t d, bool v) {
    Response r;
    r.data = d;
    r.valid = v;
    return r;
}

bool enqueue_data(int32_t data, FifoQueue& fq, ReadyValidTransaction& input_handshake) {
    int max_ticks = 100;
    for(int i = 0; i < max_ticks; i++) {
        input_handshake.producer.data = data;
        input_handshake.producer.valid = true;
        fq.tick();
        // std::cout << "Tick: " << i << " " << input_handshake.producer.valid << " " << input_handshake.consumer.ready << " data=" << input_handshake.producer.data << std::endl;
        if(input_handshake.fire()) {
            std::cout << "Transaction Enqueue Fire: " << std::endl;
            return true;
        }
    }

    // Epilogue
    input_handshake.producer.valid = false;
    return false;
}

Response dequeue_data(FifoQueue& fq, ReadyValidTransaction& output_handshake) {
    int max_ticks = 100;
    for(int i = 0; i < max_ticks; i++) {
        output_handshake.consumer.ready = true;
        fq.tick();
        if(output_handshake.fire()) {
            std::cout << "Transaction Dequeue Fire: " << output_handshake.data() << std::endl;
            return make_struct(output_handshake.data(), true);
        }
    }

    // Epilogue
    output_handshake.consumer.ready = false;
    return make_struct(-1, false);
}

void basic_test() {
    // Create a queue of size 10
    ReadyValidTransaction input_handshake;
    ReadyValidTransaction output_handshake;

    FifoQueue fq(10, &input_handshake, &output_handshake); 

    // Enqueue data
    for(int i = 0; i < 100; i++) {
        bool b = enqueue_data(i, fq, input_handshake);
        if(i < 10) {
            std::cout << " Enqueue should work - " << b << std::endl;
        } else {
            std::cout << " Enqueue should NOT work as queue size has been reached - " << b << std::endl;
        }
    }

    fq.print();

    // Dequeue data
    for(int i = 0; i < 100; i++) {
        Response r = dequeue_data(fq, output_handshake);
        std::cout << r.valid << " " << std::endl;
    }
}

int main()
{
    // Basic test
    basic_test();


    return 0;
}