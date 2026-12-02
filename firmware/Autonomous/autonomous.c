/*#include "Autonomous/autonomous.h"

#define WAYPOINT_SIZE 5 //this is the area around the waypoint (test it)

typedef struct {
    int x;
    int y;
} Waypoint;

//placeholders
static const Waypoint waypoints[] = {
    {0,0},
    {40,40},
    {100,100}
};

int waypoints_size = sizeof(waypoints)/sizeof(waypoints[0]);
static int current_waypoint = 0;

void autonomous_init(){
    current_waypoint = 0;
}

void autonomous_update(int ball_x, int ball_y){
    if(autonomous_finished()){
        return;
    }

    int target_x = waypoints[current_waypoint].x;
    int target_y = waypoints[current_waypoint].y;

    int error_x = target_x - ball_x;
    int error_y = target_y - ball_y;
    
    if(abs(error_x) <= WAYPOINT_SIZE && abs(error_y) <= WAYPOINT_SIZE){
        current_waypoint++;
        int target_x = waypoints[current_waypoint].x;
        int target_y = waypoints[current_waypoint].y;

        error_x = target_x - ball_x;
        error_y = target_y - ball_y;
    }

}

bool autonomous_finished(){
    if(current_waypoint >= waypoints_size){
        return true;
    }
}
    */