#include <stdio.h>
#include <unistd.h>
#include <pthread.h>

#include "BENSCHILLIBOWL.h"

//Feel free to play with these numbers! This is a great way to
// test your implementation.
#define BENSCHILLIBOWL_SIZE 100
#define NUM_CUSTOMERS 90
#define NUM_COOKS 10
#define ORDERS_PER_CUSTOMER 3
#define EXPECTED_NUM_ORDERS NUM_CUSTOMERS * ORDERS_PER_CUSTOMER

// Global variable for the restaurant.
BENSCHILLIBOWL *bcb;

void* BENSCHILLIBOWLCustomer(void* tid) {
	int customer_id = (int)(long) tid;

  if (bcb == NULL) {
    fprintf(stderr, "Customer #%ld: Error, BENSCHILLIBOWL pointer is NULL!\n", (long)tid);
    return NULL;
  }
    
  // Each customer places ORDERS_PER_CUSTOMER orders
  for (int i = 0; i < ORDERS_PER_CUSTOMER; i++) {

		// 1. Allocate space (memory) for an order.
    Order *new_order = (Order*) malloc(sizeof(Order));
    if (new_order == NULL) {
			perror("Failed to allocate memory for order");
			return NULL;
    }

    new_order->next = NULL; 
    new_order->order_number = 0;
        
    // 2. Select a menu item.
    new_order->menu_item = PickRandomMenuItem(); 

    // 3. Populate the order with their customer ID (order_number will be populated by AddOrder).
    new_order->customer_id = customer_id;

    // 4. Add their order to the restaurant.
    int order_num = AddOrder(bcb, new_order);
    }
    return NULL;
}


void* BENSCHILLIBOWLCook(void* tid) {

  if (bcb == NULL) {
    fprintf(stderr, "Cook #%ld: Error, BENSCHILLIBOWL pointer is NULL!\n", (long)tid);
    return NULL;
  }

	int cook_id = (int)(long) tid;
	int orders_fulfilled = 0;
	Order *order_to_fulfill;
	
	// The cook calls GetOrder until it returns NULL (loops until signal to terminate)
	while ((order_to_fulfill = GetOrder(bcb)) != NULL) {
		// Fulfill the order
		orders_fulfilled++;

		// 4. Free the space taken by the order.
		free(order_to_fulfill);
	}
	printf("Cook #%d fulfilled %d orders\n", cook_id, orders_fulfilled);
	return NULL;
}


int main() {
	// Initialize random seed
  srand(time(NULL)); 

  // 1. Open the restaurant
  bcb = OpenRestaurant(BENSCHILLIBOWL_SIZE, EXPECTED_NUM_ORDERS);

  // Create arrays to hold thread IDs
  pthread_t customer_threads[NUM_CUSTOMERS];
  pthread_t cook_threads[NUM_COOKS];
    
  // Create customers (aka producers)
  printf("Creating %d customer threads...\n", NUM_CUSTOMERS);
  for (long i = 0; i < NUM_CUSTOMERS; i++) {

    if (bcb == NULL) {
      printf("Error: bcb is NULL after OpenRestaurant!\n");
      return 1;
    }

		if (pthread_create(&customer_threads[i], NULL, BENSCHILLIBOWLCustomer, (void*)i) != 0) {
			perror("Failed to create customer thread");
			return 1;
    }
  }
    
  // Create cooks (the consumers)
  printf("Creating %d cook threads...\n", NUM_COOKS);
  for (long i = 0; i < NUM_COOKS; i++) {
    if (pthread_create(&cook_threads[i], NULL, BENSCHILLIBOWLCook, (void*)i) != 0) {
      perror("Failed to create cook thread");
      return 1;
    }
  }

  // 2. Wait for all customers to finish placing their orders
  printf("Waiting for customer threads to finish placing %d orders...\n", EXPECTED_NUM_ORDERS);
  for (int i = 0; i < NUM_CUSTOMERS; i++) {
		pthread_join(customer_threads[i], NULL);
  }
  printf("All customers finished placing orders.\n");
    
	// GetOrder handles termination and is triggered when all expected orders are placed and the queue is empty.
    
  // Wait for all the cooks to finish fulfilling orders
  printf("Waiting for cook threads to finish...\n");
  for (int i = 0; i < NUM_COOKS; i++) {
    pthread_join(cook_threads[i], NULL);
  }
  printf("All cooks finished fulfilling orders.\n");

  // 3. Close the restaurant.
  CloseRestaurant(bcb);

  return 0;
}