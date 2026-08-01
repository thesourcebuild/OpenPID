% Mirrors examples-gnuplot/basic.c: identical Kp/Ki/Kd, setpoint, output range
% and sample time, driving a simulated first-order plant, using
% pid_controller.m (a MATLAB port of src/open_pid.c/open_pid.h) in place of the C
% library, plotted natively instead of through gnuplot.
%
% Run from this directory (or add it to the MATLAB path first):
%   >> basic

Kp = 2; Ki = 5; Kd = 1;
pid = pid_controller(Kp, Ki, Kd, 0.1, 0, 255); % sample_time, out_min, out_max
pid.set_mode(1, 0); % automatic, bumpless_output = 0

Setpoint = 100;
Input = 0;
plant_gain = 0.05; % stand-in for the real sensor/actuator

N = 150;
t = (0:N-1)';
setpoint_h = zeros(N, 1);
input_h = zeros(N, 1);
output_h = zeros(N, 1);

for i = 1:N
    Output = pid.update(Setpoint, Input);
    Input = Input + (Output - Input) * plant_gain;

    setpoint_h(i) = Setpoint;
    input_h(i) = Input;
    output_h(i) = Output;
    fprintf('step %3d  Output=%7.3f  Input=%7.3f\n', i - 1, Output, Input);
end

figure('Name', 'PID_Basic');
plot(t, setpoint_h, 'LineWidth', 2, 'DisplayName', 'Setpoint');
hold on;
plot(t, input_h, 'LineWidth', 2, 'DisplayName', 'Input');
plot(t, output_h, 'LineWidth', 1, 'LineStyle', '--', 'DisplayName', 'Output');
hold off;
grid on;
xlabel('step');
ylabel('value');
title('PID Basic');
legend('Location', 'eastoutside');
