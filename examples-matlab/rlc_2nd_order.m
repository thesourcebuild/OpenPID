% Mirrors examples-gnuplot/rlc_2nd_order.c: identical Kp/Ki/Kd, setpoint,
% output range, sample time and derivative filter, driving a 2nd-order
% RLC plant with internal sub-stepping, using pid_controller.m.
%
% RLC parameters chosen so Td ≈ 3s (≈30 samples) for visible ringing:
%   ω₀  = 1/√(LC) = 3.26 rad/s
%   ζ   = R/2 · √(C/L) = 0.77 (underdamped, ~2% overshoot)
%   Td  ≈ 3.0s ≈ 30 sample periods
%
% Run from this directory (or add it to the MATLAB path first):
%   >> rlc_2nd_order

% RLC plant parameters - change to see different 2nd-order behavior
R = 1000;           % ohms
L = 200;            % henries
C = 470e-6;         % farads

w0 = 1 / sqrt(L * C);               % natural frequency, rad/s
zeta = (R / 2) * sqrt(C / L);       % damping ratio
dt = 0.1;                            % PID sample time

% Internal sub-stepping at 1ms
sub_dt = 0.001;
substeps = round(dt / sub_dt);

pwm_to_v = 5 / 255;
adc_per_volt = 1023 / 5;

Kp = 0.5; Ki = 1; Kd = 0.3;
pid = pid_controller(Kp, Ki, Kd, dt, 0, 255);
pid.set_derivative_filter(0.4);
pid.set_mode(1, 0);

Setpoint = 500;
Vc = 0;     % capacitor voltage
I_L = 0;    % inductor current
Input = 0;

rng(12345);

N = 400;
t = (0:N-1)';
setpoint_h = zeros(N, 1);
input_h = zeros(N, 1);
output_h = zeros(N, 1);

for i = 1:N
    Output = pid.update(Setpoint, Input);

    % RLC plant: sub-stepped for numerical stability
    Vin = Output * pwm_to_v;
    for j = 1:substeps
        I_L = I_L + ((Vin - Vc - R * I_L) / L) * sub_dt;
        Vc = Vc + (I_L / C) * sub_dt;
    end

    noise = randi([-10, 10]);
    Input = Vc * adc_per_volt + noise;

    setpoint_h(i) = Setpoint;
    input_h(i) = Input;
    output_h(i) = Output;
    fprintf('step %3d  Output=%7.3f  Input=%7.3f  Vc=%.3f\n', i - 1, Output, Input, Vc);
end

figure('Name', 'PID_RC_2nd_Order');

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
title('PID RLC 2nd-Order Plant');
legend('Location', 'eastoutside');

fprintf('\n--- RLC parameters ---\n');
fprintf('R = %.0f ohm, L = %.1f H, C = %.1f uF\n', R, L, C * 1e6);
fprintf('Natural frequency = %.1f rad/s  (%.1f Hz)\n', w0, w0 / (2*pi));
fprintf('Damping ratio = %.3f  (%s)\n', zeta, ...
    conditional_string(zeta < 1, 'underdamped - will overshoot', ...
                               'overdamped - no overshoot'));

function s = conditional_string(cond, a, b)
    if cond
        s = a;
    else
        s = b;
    end
end
