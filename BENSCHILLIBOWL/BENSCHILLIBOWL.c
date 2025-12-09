#include "BENSCHILLIBOWL.h"

#include <assert.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>
#include <stdio.h>
#include <stdbool.h>

bool IsEmpty(BENSCHILLIBOWL* bcb);
bool IsFull(BENSCHILLIBOWL* bcb);
static void AddOrderToBack(BENSCHILLIBOWL* bcb, Order *order);

// Global Variables aka the Menu
MenuItem BENSCHILLIBOWLMenu[] = { 
    "BensChilli", 
    "BensHalfSmoke", 
    "BensHotDog", 
    "BensChilliCheeseFries", 
    "BensShake",
    "BensHotCakes",
    "BensCake",
    "BensHamburger",
    "BensVeggieBurger",
    "BensOnionRings",
};
int BENSCHILLIBOWLMenuLength = 10;

/* Select a random item from the Menu and return it */
MenuItem PickRandomMenuItem() {
    int index = rand() % BENSCHILLIBOWLMenuLength;
    return BENSCHILLIBOWLMenu[index];
}

/* Allocate memory for the Restaurant, then create the mutex and condition variables needed to instantiate the Restaurant */

BENSCHILLIBOWL* OpenRestaurant(int max_size, int expected_num_orders) {
  // Allocate memory for the BENSCHILLIBOWL structure
  BENSCHILLIBOWL *bcb = (BENSCHILLIBOWL*) malloc(sizeof(BENSCHILLIBOWL));
  if (bcb == NULL) {
    perror("Failed to allocate memory for BENSCHILLIBOWL");
    return NULL;
  }

  // Initialize fields
  bcb->orders = NULL; // Head of the linked list (Queue is empty)
  bcb->current_size = 0;
  bcb->max_size = max_size;
  bcb->next_order_number = 0;
  bcb->orders_handled = 0;
  bcb->expected_num_orders = expected_num_orders;

  // Initialize synchronization primitives
  if (pthread_mutex_init(&bcb->mutex, NULL) != 0) {
    perror("Mutex init failed");
    free(bcb);
    return NULL;
  }

  if (pthread_cond_init(&bcb->can_add_orders, NULL) != 0) {
    perror("Condition variable 'can_add_orders' init failed");
    pthread_mutex_destroy(&bcb->mutex);
    free(bcb);
    return NULL;
  }

  if (pthread_cond_init(&bcb->can_get_orders, NULL) != 0) {
    perror("Condition variable 'can_get_orders' init failed");
    pthread_cond_destroy(&bcb->can_add_orders);
    pthread_mutex_destroy(&bcb->mutex);
    free(bcb);
    return NULL;
  }

  printf("Restaurant is open!\n");
  return bcb;
}


/* check that the number of orders received is equal to the number handled (ie.fullfilled). Remember to deallocate your resources */

void CloseRestaurant(BENSCHILLIBOWL* bcb) {
    // Fulfilled orders has to match expected total orders.
    assert(bcb->expected_num_orders == bcb->orders_handled);
    assert(bcb->orders == NULL); // Assert the queue is empty

    // Destroy synchronization objects
    pthread_mutex_destroy(&bcb->mutex);
    pthread_cond_destroy(&bcb->can_add_orders);
    pthread_cond_destroy(&bcb->can_get_orders);
    
    // Free the structure memory
    free(bcb);

    printf("Restaurant is closed!\n");
}

/* add an order to the back of queue */
int AddOrder(BENSCHILLIBOWL* bcb, Order* order) {
  // Lock the critical section
    pthread_mutex_lock(&bcb->mutex);

  // Wait while the restaurant is full (Producer waiting for space)
  while (bcb->current_size >= bcb->max_size) {
    pthread_cond_wait(&bcb->can_add_orders, &bcb->mutex);
  }
    
  // Populate the order number
  order->order_number = bcb->next_order_number++;

  // Add the order to the back of the queue
  AddOrderToBack(bcb, order);
  bcb->current_size++;

  // Signal waiting cooks that an order is available
  pthread_cond_signal(&bcb->can_get_orders);

  // Unlock the critical section and return the order number
  pthread_mutex_unlock(&bcb->mutex);
    
  return order->order_number;
}

/* remove an order from the queue */
Order *GetOrder(BENSCHILLIBOWL* bcb) {
  Order *order_to_serve = NULL;
    
  // Lock the critical section
  pthread_mutex_lock(&bcb->mutex);

  // Wait while the restaurant is empty
  while (bcb->current_size == 0) {
    // Termination condition: If all expected orders are already assigned, 
    // and the queue is empty, no more orders will ever come.
    if (bcb->next_order_number == bcb->expected_num_orders) {
      // Wake up ALL waiting cooks so they can also check the condition and exit.
      pthread_cond_broadcast(&bcb->can_get_orders);
      pthread_mutex_unlock(&bcb->mutex);
      return NULL;
    }
        
    // Wait for an order
    pthread_cond_wait(&bcb->can_get_orders, &bcb->mutex);
  }

  // Get an order from the front of the queue (Dequeue)
  order_to_serve = bcb->orders;
  bcb->orders = bcb->orders->next; // Move head pointer
  order_to_serve->next = NULL;     // Detach
    
  bcb->current_size--;
  bcb->orders_handled++;

  // Signal waiting customers that space is available
  pthread_cond_signal(&bcb->can_add_orders);

  // Unlock the critical section
  pthread_mutex_unlock(&bcb->mutex);

  return order_to_serve;
  return NULL;
}

// Optional helper functions (you can implement if you think they would be useful)
bool IsEmpty(BENSCHILLIBOWL* bcb) {
  return false;
}

bool IsFull(BENSCHILLIBOWL* bcb) {
  return false;
}

/* this methods adds order to rear of queue */
static void AddOrderToBack(BENSCHILLIBOWL* bcb, Order *order) {
  order->next = NULL;
    
  if (bcb->orders == NULL) {
    // Queue is empty, the new order is the head
    bcb->orders = order;
  } else {
    // Traverse to find the tail and attach the new order
    Order *current = bcb->orders;
    
    while (current->next != NULL) {
      current = current->next;
    }
    current->next = order;
  }
}
