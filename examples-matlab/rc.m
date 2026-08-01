% Mirrors examples-gnuplot/rc.c: identical Kp/Ki/Kd, setpoint, output range,
% sample time, derivative filter, and 10-bit ADC quantization, driving an RC
% low-pass plant.
%
% --- RC parameters ---
% R = 30000 ohm, C = 10.0 uF, tau ~300 ms, dt/tau ~0.33.
% Setpoint steps from 0 to 500 at sample 20 (controlled by STEP_SETPOINT).
%
% Uses pid_controller.m in place of the C library and matches
% examples-embedded/Arduino/rc/rc.ino.
%
% Run from this directory (or add it to the MATLAB path first):
%   >> rc

% RC plant parameters (tau = R*C = 300ms)
R = 30e3;               % ohms
C = 10e-6;              % farads
tau = R * C;            % time constant, seconds
dt = 0.1;               % sample time, must match sample_time
pwm_to_v = 5 / 255;     % PWM 0-255 -> voltage 0-5V
adc_per_volt = 1023 / 5; % voltage -> ADC 0-1023

Kp = 0.4; Ki = 0.6; Kd = 0;
pid = pid_controller(Kp, Ki, Kd, dt, 0, 255);
pid.set_derivative_filter(0.4);
pid.set_mode(1, 0);

STEP_SETPOINT = true;
step_target = 500;
step_index = 20;

if STEP_SETPOINT
    Setpoint = 0;
else
    Setpoint = step_target;
end
Input_v = 0;
Input = 0;

fprintf('\n--- RC parameters ---\n');
fprintf('R = %.0f ohm, C = %.1f uF, tau ~%.0f ms, dt/tau ~%.2f, well within sampling guidelines.\n', ...
    R, C * 1e6, tau * 1000, dt / tau);
if STEP_SETPOINT
    fprintf('Setpoint steps from 0 to %.0f at sample %d (STEP_SETPOINT = true).\n', step_target, step_index);
else
    fprintf('Setpoint is fixed at %.0f from the start (STEP_SETPOINT = false).\n', step_target);
end

N = 150;
t = (0:N-1)';
setpoint_h = zeros(N, 1);
input_h = zeros(N, 1);
output_h = zeros(N, 1);

for i = 1:N
    if STEP_SETPOINT && i == step_index + 1
        Setpoint = step_target;
    end

    Output = pid.update(Setpoint, Input);

    target_v = Output * pwm_to_v;
    Input_v = Input_v + (target_v - Input_v) * (1 - exp(-dt / tau));

    Input = round(Input_v * adc_per_volt);

    setpoint_h(i) = Setpoint;
    input_h(i) = Input;
    output_h(i) = Output;
    fprintf('step %3d  Setpoint=%7.3f  Output=%7.3f  Input=%7.3f\n', i - 1, Setpoint, Output, Input);
end

figure('Name', 'PID_RC');

yyaxis left
plot(t, setpoint_h, 'LineWidth', 2, 'DisplayName', 'Setpoint');
hold on;
plot(t, input_h, 'LineWidth', 2, 'DisplayName', 'Input');
ylabel('ADC reading (0-1023)');

yyaxis right
plot(t, output_h, 'LineWidth', 1, 'LineStyle', '--', 'DisplayName', 'Output');
ylim([0 255]);
ylabel('PWM (0-255)');
hold off;

grid on;
xlabel('step');
title('PID RC Plant');
legend('Location', 'eastoutside');
