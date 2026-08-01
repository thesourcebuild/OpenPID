% Mirrors examples-gnuplot/rc_ladder_2nd_order.c and the Arduino sketch:
% identical Kp/Ki/Kd, setpoint, output range, sample time and 10-bit
% quantized feedback, driving a second-order RC ladder plant with internal
% sub-stepping, using pid_controller.m.
%
% Set STEP_SETPOINT to true for a delayed step from 0 to 70 at step 20,
% or false for an immediate setpoint at 70.
%
% Run from this directory (or add it to the MATLAB path first):
%   >> rc_ladder_2nd_order

% RC ladder plant parameters
R1 = 4700;            % ohms
R2 = 4700;            % ohms
C1 = 22e-6;           % farads
C2 = 22e-6;           % farads

dt = 0.1;             % PID sample time, seconds
sub_dt = 0.001;       % internal sub-step, seconds
substeps = round(dt / sub_dt);

pwm_to_v = 5 / 255;
volts_to_pct = 100 / 5;

Kp = 0.8; Ki = 12; Kd = 0;
pid = pid_controller(Kp, Ki, Kd, dt, 0, 255);
pid.set_mode(1, 0);

STEP_SETPOINT = true;
step_target = 70;
step_index = 20;

if STEP_SETPOINT
    Setpoint = 0;
else
    Setpoint = step_target;
end
V1 = 0;    % intermediate ladder node voltage
V2 = 0;    % output node voltage
Input = 0;

N = 180;
t = (0:N-1)';
setpoint_h = zeros(N, 1);
input_h = zeros(N, 1);
output_h = zeros(N, 1);

for i = 1:N
    if STEP_SETPOINT && i == step_index + 1
        Setpoint = step_target;
    end

    Output = pid.update(Setpoint, Input);

    Vin = Output * pwm_to_v;
    for j = 1:substeps
        dV1 = (((Vin - V1) / R1) - ((V1 - V2) / R2)) / C1;
        dV2 = ((V1 - V2) / R2) / C2;

        V1 = V1 + dV1 * sub_dt;
        V2 = V2 + dV2 * sub_dt;
    end

    Input = round(V2 * volts_to_pct * 1023 / 100) * 100 / 1023;

    setpoint_h(i) = Setpoint;
    input_h(i) = Input;
    output_h(i) = Output;
    fprintf('step %3d  Setpoint=%6.2f  Input=%6.2f  Output=%7.3f  V2=%.3f\n', ...
        i - 1, Setpoint, Input, Output, V2);
end

figure('Name', 'PID_RC_Ladder_2nd_Order');

yyaxis left
plot(t, setpoint_h, 'LineWidth', 2, 'DisplayName', 'Setpoint');
hold on;
plot(t, input_h, 'LineWidth', 2, 'DisplayName', 'Input');
ylabel('Level (%)');
ylim([0 100]);

yyaxis right
plot(t, output_h, 'LineWidth', 1, 'LineStyle', '--', 'DisplayName', 'Output');
ylim([0 255]);
ylabel('PWM (0-255)');
hold off;

grid on;
xlabel('step');
title('PID RC Ladder 2nd Order');
legend('Location', 'eastoutside');

fprintf('\n--- RC ladder parameters ---\n');
fprintf('R1 = %.0f ohm, R2 = %.0f ohm, C1 = %.1f uF, C2 = %.1f uF\n', R1, R2, C1 * 1e6, C2 * 1e6);
fprintf('Plant dominant time constant ~270 ms, dt/τ ~0.37, well within sampling guidelines.\n');
if STEP_SETPOINT
    fprintf('Setpoint steps from 0 to %.0f at sample %d (STEP_SETPOINT = true).\n', step_target, step_index);
else
    fprintf('Setpoint is fixed at %.0f from the start (STEP_SETPOINT = false).\n', step_target);
end
