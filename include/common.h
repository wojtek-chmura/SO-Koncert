#ifndef COMMON_H
#define COMMON_H

#ifndef _XOPEN_SOURCE
#define _XOPEN_SOURCE 700
#endif

#include <sys/types.h>

#define IPC_PERMS 0600

#define LOG_DIR "logs"
#define LOG_FILE "logs/symulacja.log"
#define IPC_KEY_FILE "logs/.ipc_key"
#define PROJ_SHM 'S'
#define PROJ_SEM 'M'

// Uklad sali: parter (12 rzedow), balkony, 10 loz po 4 miejsca
#define PARTER_ROWS 12
#define BOX_COUNT 10
#define BOX_SEATS 4

#define DEFAULT_PARTER 120     // 12 * 10 miejsc 
#define DEFAULT_BALCONY 40
#define DEFAULT_MAX_CLIENTS 250
#define DEFAULT_TIMEOUT_S 5     // domyslny timeout rezerwacji Ti [s] 

// Ceny bazowe biletów
#define PRICE_PARTER 100.0
#define PRICE_BALCONY 80.0
#define PRICE_BOX 150.0

// Maksymalny rozmiar tablicy miejsc w pamieci dzielonej
#define MAX_PARTER_SEATS 144
#define MAX_BALCONY_SEATS 48
#define MAX_SEATS (MAX_PARTER_SEATS + MAX_BALCONY_SEATS + BOX_COUNT * BOX_SEATS)

typedef enum {
    ZONE_PARTER = 0,
    ZONE_BALCONY = 1,
    ZONE_BOX = 2
} SeatZone;

typedef enum {
    SEAT_FREE = 0,
    SEAT_RESERVED = 1,
    SEAT_SOLD
} SeatStatus;

// Pojedyncze miejsce na sali
typedef struct {
    int id;
    SeatZone zone;
    int row_or_box;
    int number_in_unit;
    double base_price;
    SeatStatus status;
    pid_t owner_pid;
} Seat;

// Podstawowy stan sali w pamieci dzielonej (na razie)
typedef struct {
    int parter_seats;
    int balcony_seats;
    int total_seats;
    int reservation_timeout;
    int max_clients;
    int simulation_running;
    Seat seats[MAX_SEATS];
} ConcertState;




#endif