/***************************************************************/
/*                                                             */
/* lizard.cpp                                                  */
/*                                                             */
/* To compile, you need all the files listed below             */
/*   lizard.cpp                                                */
/*                                                             */
/* Be sure to use the -lpthread option for the compile command */
/*   g++ -g -Wall -std=c++11 lizard.cpp -o lizard -pthread     */
/*                                                             */
/* Execute with the -d command-line option to enable debugging */
/* output. For example,                                        */
/* ./lizard -d                                                 */
/*                                                             */
/* EXTRA CREDIT: Unidirectional crossing implemented (CJ)      */ // CJ
/***************************************************************/

#include <iostream>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <iostream>
#include <thread>
#include <mutex>
#include <vector>
#include <semaphore.h> // CJ - added for extra credit unidirectional solution
#include <condition_variable>

using namespace std;

/*
 * This is a stub file. It contains very little code and what
 * it does contain may need to be altered or removed. It is
 * only provided for a starting point.
 *
 * The comments are probably useful.
 */

/*
 * Define "constant" values here
 */

/*
 * Make this 1 to check for lizards travelling in both directions
 * Leave it 0 to allow bidirectional travel
 */
#define UNIDIRECTIONAL 1 // CJ - set for extra credit (unidirectional mode)

/*
 * Set this to the number of seconds you want the lizard world to
 * be simulated.
 * Try 30 for development and 120 for more thorough testing.
 */
#define WORLDEND 180

/*
 * Number of lizard threads to create
 */
#define NUM_LIZARDS 20

/*
 * Number of cat threads to create
 */
#define NUM_CATS 2

/*
 * Maximum lizards crossing at once before alerting cats
 */
#define MAX_LIZARD_CROSSING 4

/*
 * Maximum seconds for a lizard to sleep
 */
#define MAX_LIZARD_SLEEP 3

/*
 * Maximum seconds for a cat to sleep
 */
#define MAX_CAT_SLEEP 3

/*
 * Maximum seconds for a lizard to eat
 */
#define MAX_LIZARD_EAT 5

/*
 * Number of seconds it takes to cross the driveway
 */
#define CROSS_SECONDS 2

/*
 * Declare global variables here
 */

sem_t maxLizards; // CJ - semaphore to limit concurrent crossers
sem_t sem_mutex; // CJ - binary semaphore acting like a mutex for counters
sem_t sago2MonkeyGrass; // CJ - token semaphore for sago->monkey direction
sem_t monkeyGrass2Sago; // CJ - token semaphore for monkey->sago direction

condition_variable var_sago2MonkeyGrass;
condition_variable var_monkeyGrass2Sago;

mutex mutex_direction;
mutex mutex_count;

int currentDirection = 0;

int waitingSago2MonkeyGrass = 0; // CJ - number waiting to go sago->monkey
int waitingMonkeyGrass2Sago = 0; // CJ - number waiting to go monkey->sago

/**************************************************/
/* Please leave these variables alone. They are  */
/* used to check the proper functioning of your   */
/* program. They should only be used in the code  */
/* I have provided.                               */
/**************************************************/
int numCrossingSago2MonkeyGrass;
int numCrossingMonkeyGrass2Sago;
int debug;
int running;
/**************************************************/

/**
 * This class models a cat that sleep, wakes-up, checks on lizards in the driveway
 * and goes back to sleep. If the cat sees enough lizards it "plays" with them.
 */
class Cat {
    int _id; // the Id of the cat
    thread* _catThread; // the thread simulating the cat
  public:
    Cat (int id);
    int getId();
    void run();
    void wait();
  private:
    void sleepNow();
    static void catThread (Cat *aCat);
};

/**
 * Constructs a cat.
 *
 * @param id - the Id of the cat
 */
Cat::Cat (int id)
{
    _id = id;
}

/**
 * Returns the Id of the cat.
 *
 * @return the Id of a cat
 */
int Cat::getId()
{
    return _id;
}

/**
 * Launches a cat thread.
 *
 * Status: Incomplete - Make changes to this code.
 */
void Cat::run()
{
    // launch the thread to simulate the cat's behavior
    _catThread = new thread(catThread, this); // CJ - started cat thread
}

/**
 * Waits for a cat to finish running.
 *
 * Status: Incomplete - Make changes to this code.
 */
void Cat::wait()
{
    // wait for the thread to terminate
    if (_catThread != NULL) { // CJ
        _catThread->join(); // CJ
    } // CJ
}

/**
 * Simulate a cat sleeping for a random amount of time
 *
 *
 * @return N/A
 *
 * Status: Complete - No need to change any of this code.
 */
void Cat::sleepNow()
{
    int sleepSeconds;
    sleepSeconds = 1 + (int)(random() / (double)RAND_MAX * MAX_CAT_SLEEP);
    if (debug)
    {
        cout << "[" << _id << "] cat sleeping for " << sleepSeconds << " seconds" << endl;
        cout << flush;
    }
    sleep( sleepSeconds );
    if (debug)
    {
        cout << "[" << _id << "] cat awake" << endl;
        cout << flush;
    }
}

/**
 *
 * This simulates a cat that is sleeping and occasionally checking on
 * the driveway on lizards.
 *
 * @param aCat - a cat that is being run concurrently
 *
 * @return - N/A
 *
 * Status: Incomplete - Make changes as you see are necessary.
 */
void Cat::catThread (Cat *aCat)
{
    if (debug)
    {
        cout << "[" << aCat->getId() << "] cat is alive\n";
        cout << flush;
    }
    while(running)
    {
        aCat->sleepNow();

        /*
         * Check for too many lizards crossing
         */
        // sem_wait(&sem_mutex); // CJ - protect read of shared counters
        mutex_count.lock();
        if (numCrossingSago2MonkeyGrass + numCrossingMonkeyGrass2Sago > MAX_LIZARD_CROSSING)
        {
            cout << "\tThe cats are happy - they have toys.\n";
            exit( -1 );
        }
        mutex_count.unlock();
        // sem_post(&sem_mutex); // CJ - release protection
    }
}

class Lizard {
    int _id; // the Id of the lizard
    thread* _aLizard; // the thread simulating the lizard
    int myDirection = 0;
  public:
    Lizard(int id);
    int getId();
    void run();
    void wait();
  private:
    void sago2MonkeyGrassIsSafe();
    void crossSago2MonkeyGrass();
    void madeIt2MonkeyGrass();
    void eat();
    void monkeyGrass2SagoIsSafe();
    void crossMonkeyGrass2Sago();
    void madeIt2Sago();
    void sleepNow();
    static void lizardThread(Lizard *aLizard);
};

/**
 * Constructs a lizard.
 *
 * @param id - the Id of the lizard
 */
Lizard::Lizard (int id)
{
    _id = id;
}

/**
 * Returns the Id of the lizard.
 *
 * @return the Id of a lizard
 *
 * Status: Complete - No need to change any of this code
 */
int Lizard::getId()
{
    return _id;
}

/**
 * Launches a lizard thread.
 *
 * Status: Complete - No need to change any of this code.
 */
void Lizard::run()
{
    // launch the thread to simulate the lizard's behavior
    _aLizard = new thread ( lizardThread, this);
}

/**
 * Waits for a lizard to finish running.
 *
 * Status: Complete - No need to change any of this code.
 */
void Lizard::wait()
{
    // wait for the thread to terminate
    if (_aLizard != NULL) {
        _aLizard->join();
    }
}

/**
 * Simulate a lizard sleeping for a random amount of time
 *
 * Status: Complete - No need to change any of this code.
 */
void Lizard::sleepNow()
{
    int sleepSeconds;
    sleepSeconds = 1 + (int)(random() / (double)RAND_MAX * MAX_LIZARD_SLEEP);
    if (debug)
    {
        cout << "[" << _id << "] sleeping for " << sleepSeconds << " seconds" << endl;
        cout << flush;
    }
    sleep( sleepSeconds );
    if (debug)
    {
        cout << "[" << _id << "] awake" << endl;
        cout << flush;
    }
}

/**
 *
 * Returns when it is safe for this lizard to cross from the sago
 * to the monkey grass. Should use some synchronization
 * facilities (lock/semaphore) here.
 *
 * Status: Implemented for extra credit unidirectional behavior.
 */
void Lizard::sago2MonkeyGrassIsSafe()
{
    if (debug)
    {
        cout << "[" << _id << "] checking sago -> monkey grass" << endl;
        cout << flush;
    }

    // lizard is blocked if the direction isn't there direction
    {
        std::unique_lock<std::mutex> lock(mutex_count);
        waitingSago2MonkeyGrass++;

        if (debug) {
            cout << "[" << _id << "] lizard is waiting to cross sago -> monkey grass" << endl; // CJ
            cout << flush; // CJ
        }

        while (currentDirection != myDirection) {
            var_sago2MonkeyGrass.wait(lock);
        }

        if (debug) {
            cout << "[" << _id << "] lizard is leaving the queue room to cross sago -> monkey grass" << endl; // CJ
            cout << flush; // CJ
        }
        waitingSago2MonkeyGrass--;
    }

    sem_wait(&maxLizards);

    // lizard leaves the waiting room and begins to cross
    mutex_count.lock();
    numCrossingSago2MonkeyGrass++;
    mutex_count.unlock();
    // mark that we are waiting in this direction
    // sem_wait(&sem_mutex); // CJ
    // waitingSago2MonkeyGrass++; // CJ
    // sem_post(&sem_mutex); // CJ

    // // wait for direction token (sago->monkey) to be available
    // sem_wait(&sago2MonkeyGrass); // CJ

    // // acquire a crossing slot (limit concurrent crossers)
    // sem_wait(&maxLizards); // CJ

    // // move from waiting to crossing atomically and check opposite direction
    // sem_wait(&sem_mutex); // CJ
    // waitingSago2MonkeyGrass--; // CJ
    // numCrossingSago2MonkeyGrass++; // CJ

    // safety check (should never happen in correct unidirectional implementation)
    if (UNIDIRECTIONAL && numCrossingMonkeyGrass2Sago > 0) { // CJ
        cerr << "\tCrash!  We have a pile-up on the concrete." << endl; // CJ
        cerr << "\t" << numCrossingSago2MonkeyGrass << " crossing sago -> monkey grass" << endl; // CJ
        cerr << "\t" << numCrossingMonkeyGrass2Sago << " crossing monkey grass -> sago" << endl; // CJ
        exit(-1); // CJ
    }
    // allow next same-direction lizard to attempt to take direction token
    // sem_post(&sago2MonkeyGrass); // CJ
    // sem_post(&sem_mutex); // CJ

    if (debug)
    {
        cout << "[" << _id << "] thinks sago -> monkey grass is safe" << endl; // CJ
        cout << flush; // CJ
    }
    return;
}

/**
 *
 * Delays for 1 second to simulate crossing from the sago to
 * the monkey grass.
 *
 * Status: Implemented for extra credit (counter updates already done in isSafe).
 */
void Lizard::crossSago2MonkeyGrass()
{
    if (debug)
    {
        cout << "[" << _id << "] crossing sago -> monkey grass" << endl;
        cout << flush;
    }
    /*
     * crossing already accounted for in sago2MonkeyGrassIsSafe()
     */
    /*
     * It takes a while to cross, so simulate it
     */
    sleep( CROSS_SECONDS );

    /*
     * That one seems to have made it
     */
    // sem_wait(&sem_mutex); // CJ
    // numCrossingSago2MonkeyGrass--; // CJ
    // sem_post(&sem_mutex); // CJ
}

/**
 * Tells others they can go now
 *
 * Status: Implemented for extra credit (may open opposite direction).
 */
void Lizard::madeIt2MonkeyGrass()
{
    // changes the lizard's direction
    myDirection = 1;
    /*
     * Whew, made it across
     */
    if (debug)
    {
        cout << "[" << _id << "] made the sago -> monkey grass crossing" << endl;
        cout << flush;
    }

    // last lizard wakes up all lizards on the opposite side if at least one lizard is present
    mutex_count.lock();
    numCrossingSago2MonkeyGrass--;
    if (waitingMonkeyGrass2Sago > 0 && numCrossingSago2MonkeyGrass == 0) {
        currentDirection = 1;
        var_monkeyGrass2Sago.notify_all();

      if (debug) {
          cout << "[" << _id << "] last lizard is sigaled all waiting in monkey grass to cross!" << endl; // CJ
          cout << "current direction: " << currentDirection << endl;
          cout << flush; // CJ
      }
    }
    mutex_count.unlock();

    // tells any lizard they can proceed to cross
    sem_post(&maxLizards);

    // sem_post(&maxLizards); // CJ - free up a crossing slot

    // // If nobody is crossing or waiting in current direction, open opposite
    // sem_wait(&sem_mutex); // CJ
    // if (numCrossingSago2MonkeyGrass == 0 && waitingSago2MonkeyGrass == 0) { // CJ
    //     sem_post(&monkeyGrass2Sago); // CJ
    // }
    // sem_post(&sem_mutex); // CJ
}

/**
 * Simulate a lizard eating for a random amount of time
 *
 * Status: Complete - No need to change any of this code.
 */
void Lizard::eat()
{
    int eatSeconds;
    eatSeconds = 1 + (int)(random() / (double)RAND_MAX * MAX_LIZARD_EAT);
    if (debug)
    {
        cout << "[" << _id << "] eating for " << eatSeconds << " seconds" << endl;
        cout << flush;
    }
    /*
     * Simulate eating by blocking for a few seconds
     */
    sleep( eatSeconds );
    if (debug)
    {
        cout << "[" << _id << "] finished eating" << endl;
        cout << flush;
    }
}

/**
 * Returns when it is safe for this lizard to cross from the monkey
 * grass to the sago. Should use some synchronization
 * facilities (lock/semaphore) here.
 *
 * Status: Implemented for extra credit unidirectional behavior.
 */
void Lizard::monkeyGrass2SagoIsSafe()
{
    if (debug)
    {
        cout << "[" << _id << "] checking monkey grass -> sago" << endl;
        cout << flush;
    }

    // lizard goes in the waiting for monkey grass -> sago
    // lizard is blocked if it isn't there direction
    {
        std::unique_lock<std::mutex> lock(mutex_count);
        waitingMonkeyGrass2Sago++;
        
        if (debug) {
            cout << "[" << _id << "] lizard is waiting to cross monkey grass -> sago" << endl; // CJ
            cout << flush; // CJ
        }

        while (currentDirection != myDirection) {
            var_monkeyGrass2Sago.wait(lock); // lizard waits here until signaled
        }

        if (debug) {
            cout << "[" << _id << "] lizard is leaving the queue room to cross monkey grass -> sago " << endl; // CJ
            cout << flush; // CJ
        }
        waitingMonkeyGrass2Sago--;
    }

    sem_wait(&maxLizards);

    // lizard leaves the waiting room and proceeds to cross
    mutex_count.lock();
    numCrossingMonkeyGrass2Sago++;
    mutex_count.unlock();

    // // mark that we are waiting in this direction
    // sem_wait(&sem_mutex); // CJ
    // waitingMonkeyGrass2Sago++; // CJ
    // sem_post(&sem_mutex); // CJ

    // // wait for direction token (monkey->sago) to be available
    // sem_wait(&monkeyGrass2Sago); // CJ

    // // acquire a crossing slot
    // sem_wait(&maxLizards); // CJ

    // // move from waiting to crossing atomically and check opposite direction
    // sem_wait(&sem_mutex); // CJ
    // waitingMonkeyGrass2Sago--; // CJ
    // numCrossingMonkeyGrass2Sago++; // CJ
    if (UNIDIRECTIONAL && numCrossingSago2MonkeyGrass > 0) { // CJ
        cerr << "\tCrash!  We have a pile-up on the concrete." << endl; // CJ
        cerr << "\t" << numCrossingSago2MonkeyGrass << " crossing sago -> monkey grass" << endl; // CJ
        cerr << "\t" << numCrossingMonkeyGrass2Sago << " crossing monkey grass -> sago" << endl; // CJ
        exit(-1); // CJ
    }
    // // allow next same-direction lizard to try to take direction token
    // sem_post(&monkeyGrass2Sago); // CJ
    // sem_post(&sem_mutex); // CJ

    if (debug)
    {
        cout << "[" << _id << "] thinks monkey grass -> sago is safe" << endl; // CJ
        cout << flush; // CJ
    }
    return;
}

/**
 * Delays for 1 second to simulate crossing from the monkey
 * grass to the sago.
 *
 * Status: Implemented for extra credit (counter updates already done in isSafe).
 */
void Lizard::crossMonkeyGrass2Sago()
{
    if (debug)
    {
        cout << "[" << _id << "] crossing monkey grass -> sago" << endl;
        cout << flush;
    }
    /*
     * It takes a while to cross, so simulate it
     */
    sleep( CROSS_SECONDS );
    /*
     * That one seems to have made it
     */
    // sem_wait(&sem_mutex); // CJ
    // numCrossingMonkeyGrass2Sago--; // CJ
    // sem_post(&sem_mutex); // CJ
}

/**
 *
 * Tells others they can go now
 *
 * Status: Implemented for extra credit (may open opposite direction).
 */
void Lizard::madeIt2Sago()
{
    myDirection = 0;
    /*
     * Whew, made it across
     */
    if (debug)
    {
        cout << "[" << _id << "] made the monkey grass -> sago crossing" << endl;
        cout << flush;
    }

    // last lizard notifies all if there is at least one lizard waiting to proceed in the opposite direction
    mutex_count.lock();
    numCrossingMonkeyGrass2Sago--;
    if (waitingSago2MonkeyGrass > 0 && numCrossingMonkeyGrass2Sago == 0) {
      currentDirection = 0;
      var_sago2MonkeyGrass.notify_all();

      if (debug) {
          cout << "[" << _id << "] last lizard signaled all waiting in sago to cross!" << endl; // CJ
          cout << "current direction: " << currentDirection << endl;
          cout << flush; // CJ
      }
    }
    mutex_count.unlock();

    sem_post(&maxLizards);
    // sem_post(&maxLizards); // CJ - free crossing slot

    // sem_wait(&sem_mutex); // CJ
    // if (numCrossingMonkeyGrass2Sago == 0 && waitingMonkeyGrass2Sago == 0) { // CJ
    //     sem_post(&sago2MonkeyGrass); // CJ
    // }
    // sem_post(&sem_mutex); // CJ
}

/**
 * Follows the algorithm provided in the assignment
 * description to simulate lizards crossing back and forth
 * between a sago palm and some monkey grass.
 *
 * @param aLizard - the lizard to be executed concurrently
 *
 * @return N/A
 * Status: Implemented for extra credit unidirectional behavior.
 */
void Lizard::lizardThread(Lizard *aLizard)
{
    if (debug)
    {
        cout << "[" << aLizard->getId() << "] lizard is alive" << endl;
        cout << flush;
    }
    while(running)
    {
        // lizard from sago to monkey grass
        aLizard->sleepNow();
        aLizard->sago2MonkeyGrassIsSafe();
        aLizard->crossSago2MonkeyGrass();
        aLizard->madeIt2MonkeyGrass();
        aLizard->eat();

        // lizard from monkey grass to sago
        aLizard->monkeyGrass2SagoIsSafe();
        aLizard->crossMonkeyGrass2Sago();
        aLizard->madeIt2Sago();
        aLizard->sleepNow();
    }
}

/*
 * main()
 *
 * Should initialize variables, locks, semaphores, etc.
 * Should start the cat thread and the lizard threads
 * Should block until all threads have terminated
 * Status: Completed with extra credit additions (CJ)
 */
int main(int argc, char **argv)
{
    /*
     * Declare local variables
     */

    /*
     * Check for the debugging flag (-d)
     */
    debug = 0;
    if (argc > 1)
        if (strncmp(argv[1], "-d", 2) == 0)
            debug = 1;

    /*
     * Initialize variables
     */
    numCrossingSago2MonkeyGrass = 0;
    numCrossingMonkeyGrass2Sago = 0;
    running = 1;

    /*
     * Initialize random number generator
     */
    srandom( (unsigned int)time(NULL) );

    /*
     * Initialize locks and/or semaphores
     */
    sem_init(&sago2MonkeyGrass, 0, 1); // CJ - allow sago->monkey direction initially
    sem_init(&monkeyGrass2Sago, 0, 0); // CJ - other direction closed initially
    sem_init(&maxLizards, 0, MAX_LIZARD_CROSSING); // CJ - allow up to MAX concurrent
    sem_init(&sem_mutex, 0, 1); // CJ - binary semaphore to protect counters

    /*
     * Create NUM_LIZARDS lizard threads
     */
    vector<Lizard*> allLizards;
    for (int i=0; i < NUM_LIZARDS; i++) {
        allLizards.push_back(new Lizard(i));
    }

    /*
     * Create NUM_CATS cat threads
     */
    vector<Cat*> allCats;
    for (int i = 0; i < NUM_CATS; ++i) { // CJ
        allCats.push_back(new Cat(i)); // CJ
    }

    /*
     * Run NUM_LIZARDS and NUM_CATS threads
     */
    for (int i=0; i < NUM_LIZARDS; i++) {
        allLizards[i]->run();
    }
    for (int i = 0; i < int(allCats.size()); ++i) { // CJ
        allCats[i]->run(); // CJ
    }

    /*
     * Now let the world run for a while
     */
    sleep( WORLDEND );

    /*
     * That's it - the end of the world
     */
    running = 0;

    // CJ - unblock any threads waiting on semaphores so they can exit cleanly
    // for (int i = 0; i < NUM_LIZARDS; ++i) { // CJ
    //     sem_post(&sago2MonkeyGrass); // CJ
    //     sem_post(&monkeyGrass2Sago); // CJ
    //     sem_post(&maxLizards); // CJ
    // } // CJ

    /*
     * Wait until all threads terminate
     */
    for (int i = 0; i < int(allLizards.size()); ++i) {
        allLizards[i]->wait();
    }

    for (int i = 0; i < int(allCats.size()); ++i) { // CJ
        allCats[i]->wait(); // CJ
    } // CJ

    /*
     * Delete the locks and semaphores
     */
    sem_destroy(&sago2MonkeyGrass); // CJ
    sem_destroy(&monkeyGrass2Sago); // CJ
    sem_destroy(&maxLizards); // CJ
    sem_destroy(&sem_mutex); // CJ

    /*
     * Delete all cat and lizard objects
     */
    for (auto ptr: allLizards) {
        delete ptr;
    }
    for (auto ptr: allCats) { // CJ
        delete ptr; // CJ
    } // CJ

    /*
     * Exit happily
     */
    cout << "World has ended!\n"; // CJ
    return 0;
}
