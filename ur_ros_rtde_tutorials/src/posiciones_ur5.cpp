#include <vector>
#include <utility>
#include <cmath>
#include <iostream>
#include <algorithm> // Para std::clamp

#include <rclcpp/rclcpp.hpp>
#include <ur_ros_rtde_simple_clients/simple_action_client_template.hpp>
#include <ur_ros_rtde_simple_clients/simple_service_client_template.hpp>
#include <ur_ros_rtde_msgs/action/execute_trajectory.hpp>

// Definir PI si no está definido (aunque cmath suele tener M_PI)
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Función auxiliar para convertir grados a radianes
double deg2rad(double degrees) {
    return degrees * M_PI / 180.0;
}

// const std::vector<std::pair<double, double>> coordinates = {
//     {0.455811, 0.315443}, {0.455960, 0.325632}, {0.473188, 0.331187}, {0.486715, 0.343063},
//     {0.467623, 0.342038}, {0.447640, 0.340957}, {0.427722, 0.339869}, {0.408815, 0.338824},
//     {0.421853, 0.328421}, {0.438843, 0.324715}, {0.438682, 0.314533}, {0.455811, 0.315443},
//     {0.451127, 0.444395}, {0.449121, 0.436702}, {0.446210, 0.431805}, {0.441394, 0.425860},
//     {0.437554, 0.421865}, {0.414534, 0.397026}, {0.409732, 0.391123}, {0.406796, 0.384395},
//     {0.404800, 0.377729}, {0.406568, 0.371284}, {0.468878, 0.436397}, {0.464263, 0.428097},
//     {0.455813, 0.418876}, {0.451453, 0.414484}, {0.442706, 0.405406}, {0.438314, 0.400895},
//     {0.433529, 0.396170}, {0.424232, 0.386397}, {0.420335, 0.380832}, {0.417407, 0.374521},
//     {0.416239, 0.368112}, {0.475430, 0.420242}, {0.471527, 0.413416}, {0.466704, 0.408432},
//     {0.461869, 0.402512}, {0.451287, 0.392521}, {0.446475, 0.387561}, {0.436855, 0.377657},
//     {0.432979, 0.371830}, {0.427119, 0.360302}, {0.426994, 0.352843}, {0.487622, 0.407731},
//     {0.477940, 0.396834}, {0.473124, 0.392806}, {0.467346, 0.387790}, {0.462522, 0.382833},
//     {0.457700, 0.377882}, {0.452866, 0.372000}, {0.446048, 0.360418}, {0.490256, 0.391885},
//     {0.486345, 0.385096}, {0.481494, 0.379201}, {0.475693, 0.373262}, {0.469909, 0.368268},
//     {0.466018, 0.362449}, {0.461093, 0.350991}
// };

const std::vector<std::pair<double, double>> coordinates = {
    {0.53, 0.403}, {0.53, 0.414}, {0.548, 0.419}, {0.562, 0.431},
    {0.542, 0.431}, {0.521, 0.431}, {0.5, 0.431}, {0.48, 0.431},
    {0.494, 0.419}, {0.512, 0.414}, {0.512, 0.403}, {0.53, 0.403},
    {0.523, 0.541}, {0.521, 0.533}, {0.518, 0.528}, {0.513, 0.522},
    {0.509, 0.518}, {0.485, 0.493}, {0.48, 0.487}, {0.477, 0.48},
    {0.475, 0.473}, {0.477, 0.466}, {0.541853, 0.531483}, {0.53712, 0.522989},
    {0.528352, 0.513734}, {0.523819, 0.509339}, {0.514722, 0.500224}, {0.510151, 0.495691},
    {0.505165, 0.490948}, {0.495481, 0.481089}, {0.491446, 0.475382}, {0.488453, 0.468811},
    {0.487329, 0.462022}, {0.549, 0.514}, {0.545, 0.507}, {0.54, 0.502},
    {0.535, 0.496}, {0.524, 0.486}, {0.519, 0.481}, {0.509, 0.471},
    {0.505, 0.465}, {0.499, 0.453}, {0.499, 0.445}, {0.562, 0.5},
    {0.552, 0.489}, {0.547, 0.485}, {0.541, 0.48}, {0.536, 0.475},
    {0.531, 0.47}, {0.526, 0.464}, {0.519, 0.452}, {0.565, 0.483},
    {0.561, 0.476}, {0.556, 0.47}, {0.55, 0.464}, {0.544, 0.459},
    {0.54, 0.453}, {0.535, 0.441}
};

std::vector<double> inverse_kinematics(double x, double y) {
    // Longitudes de eslabones (UR5 parameters approx)
    double L0 = 0.089159;
    double L1 = 0.425;
    double L2 = 0.39225;
    double L3 = 0.089159;

    // Declaración de variables corregida
    double y_off = y - L0;
    double x_off = x;

    // Corregido: pow(base, exp) y deg2rad para trig
    // L_eff = sqrt( (L2 + L3*cos(30))^2 + ... )
    double term1 = L2 + L3 * std::cos(deg2rad(30.0));
    double term2 = L3 * std::sin(deg2rad(30.0));
    double L_eff = std::sqrt(std::pow(term1, 2) + std::pow(term2, 2));

    double Psi = std::atan2(term2, term1);

    // Corregido: pow(x, 2)
    double numerator = std::pow(x_off, 2) + std::pow(y_off, 2) - std::pow(L1, 2) - std::pow(L_eff, 2);
    double denominator = 2 * L1 * L_eff;
    
    // Protección contra errores numéricos (D debe estar entre -1 y 1)
    double D = numerator / denominator;
    if (D > 1.0) D = 1.0;
    if (D < -1.0) D = -1.0;

    // Corregido: sqrt(1 - D^2) para obtener el seno a partir del coseno
    double theta2_off = std::atan2(std::sqrt(1 - std::pow(D, 2)), D); 
    
    double theta_2 = theta2_off - Psi;

    double theta_1 = std::atan2(y_off, x_off) - std::atan2(L_eff * std::sin(theta2_off), L1 + L_eff * std::cos(theta2_off));

    // --- ASIGNACIÓN DE SALIDAS (Todo en Radianes) ---
    
    // Base fija a 90 grados (convertido a rad)
    double th1 = deg2rad(270);  //90
    
    // Hombro y Codo calculados
    double th2 = theta_1;
    double th3 = theta_2;
    
    // Muñecas
    double th4 = deg2rad(30.0); // 30 grados convertidos a rad
    double th5 = 0.0;
    double th6 = 0.0;

    return {th1, th2, th3, th4, th5, th6};
}

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<rclcpp::Node>("evaluate_corrector_node");
    auto node_act = std::make_shared<rclcpp::Node>("evaluate_corrector_action_client_node");

    auto action_client = simple_action_client_template(node_act);

    ur_ros_rtde_msgs::action::ExecuteTrajectory::Goal goal_msg;
    goal_msg.acceleration = 0.1; // Reduje velocidad por seguridad
    goal_msg.speed = 0.1;
    goal_msg.deceleration = 0.5;
    
    ur_ros_rtde_msgs::msg::Vector joint_vector;

    RCLCPP_INFO(node->get_logger(), "Procesando %zu coordenadas...", coordinates.size());

    for (const auto& point : coordinates) {
        double target_x = point.first;
        double target_y = point.second;

        // Calcular IK
        std::vector<double> joints = inverse_kinematics(target_x, target_y);

        // Verificar validez (NaN check simple)
        bool any_nan = false;
        for(double j : joints) if(std::isnan(j)) any_nan = true;
        
        if (any_nan) {
            RCLCPP_ERROR(node->get_logger(), "Error Matemático en IK para punto: %f, %f", target_x, target_y);
            continue; 
        }

        joint_vector.vector = joints;
        goal_msg.trajectory.push_back(joint_vector);
    }

    if (!goal_msg.trajectory.empty()) {
        RCLCPP_INFO(node->get_logger(), "Enviando trayectoria con %zu puntos...", goal_msg.trajectory.size());
        action_client.send_goal<ur_ros_rtde_msgs::action::ExecuteTrajectory>("ur_ros_rtde/execute_trajectory_command", goal_msg);
    } else {
        RCLCPP_WARN(node->get_logger(), "La trayectoria está vacía, no se envía nada.");
    }

    rclcpp::shutdown();
    return 0;
}