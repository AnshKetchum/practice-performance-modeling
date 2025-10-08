#include "stdlib.h"

// Producer Side Interface
class ReadyValidProducer {

    public:
        bool valid;
        u_int32_t data; // 32 bits of data will be transmitted at once

        ReadyValidProducer(): valid(false), data(0) {}
};

// Consumer Side Interface
class ReadyValidConsumer {

    public:
        bool ready;
        u_int32_t data; // 32 bits of data will be transmitted at once
        ReadyValidConsumer(): ready(false), data(0) {}
};

class ReadyValidTransaction {

    public:
        ReadyValidProducer producer;
        ReadyValidConsumer consumer;

        ReadyValidTransaction(): producer(), consumer() {}

        inline bool fire() {
            return this->producer.valid && this->consumer.ready;
        }

        inline u_int32_t data() {
            return this->producer.data;
        }
};