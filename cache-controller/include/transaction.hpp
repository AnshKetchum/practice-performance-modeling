#include "stdlib.h"

// Producer Side Interface
template <class T> class ReadyValidProducer {

    public:
        bool valid;
        T data; 

        ReadyValidProducer(): valid(false), data() {}
};

// Consumer Side Interface
template <class T> class ReadyValidConsumer {

    public:
        bool ready;
        T data; 
        ReadyValidConsumer(): ready(false), data() {}
};

template<class T> class ReadyValidTransaction {

    public:
        ReadyValidProducer<T> producer;
        ReadyValidConsumer<T> consumer;

        ReadyValidTransaction(): producer(), consumer() {}

        inline bool fire() {
            return this->producer.valid && this->consumer.ready;
        }

        inline T data() {
            return this->producer.data;
        }
};