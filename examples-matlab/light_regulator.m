% Mirrors examples-gnuplot/light_regulator.c: identical Kp/Ki/Kd, setpoint,
% output range, sample time, and derivative filter, driving a simulated
% LED-LDR light loop (photoconductive response lag + fixed-seed sensor
% noise) using pid_controller.m in place of the C library.
%
% Note: MATLAB's RNG and C's rand() aren't the same algorithm, so this
% won't reproduce the exact same noise sequence (or exact numbers) as the
% C version - it converges to the same qualitative behavior (settles near
% the setpoint with jittery mid-range Output, doesn't bang between 0/255),
% verified by actually running it, not just assumed from the C port.
%
% Run from this directory (or add it to the MATLAB path first):
%   >> light_regulator

Kp = 2.5; Ki = 6; Kd = 0.3;
pid = pid_controller(Kp, Ki, Kd, 0.01, 0, 255); % sample_time, out_min, out_max

% tau=0.4 stays at its physical 0.4s low-pass time constant; it is NOT
% scaled down with the faster sample time. Verified: scaling it (tau=0.04,
% still 4x the 10ms dt) keeps the same relative smoothing but multiplies the
% filter's per-step input gain 2*Kd/(2*tau+dt) tenfold, so the fixed
% +/-10-count sensor noise makes Output bang between 0 and 255 and never
% settle. Keeping tau=0.4 keeps the noise gain close to the original while
% smoothing even harder (2*tau/dt now 80, still > the dt/2 degeneracy).
pid.set_derivative_filter(0.4);
pid.set_mode(1, 0); % automatic, bumpless_output = 0

Setpoint = 500; % target LDR reading, 0-1023 - matches the real sketch's default
true_light = 0; % the LDR's actual light-driven reading, noise-free
Input = 0;      % what pid.update() sees: true_light + sensor noise

% 0.005, matching basic.m's plant_gain scaled to the 10ms sample (same
% physical LDR time constant), not a faster value: verified that a
% fast-reacting plant (e.g. 0.3, reaching ~30% of its target reading within
% one 10ms sample) is quick enough, relative to these Kp/Ki/Kd, to sustain
% a full-scale 0/255 bang-bang limit cycle that never settles - the
% controller can't react before the plant has already swung past the
% setpoint within the same sample.
response_gain = 0.005; % LDR response per 10ms sample
pwm_to_adc = 1023 / 255; % steady-state LED-PWM -> LDR-reading scale

rng(12345); % fixed seed: noisy, but exactly reproducible run to run

N = 1500;
t = (0:N-1)';
setpoint_h = zeros(N, 1);
input_h = zeros(N, 1);
output_h = zeros(N, 1);

for i = 1:N
    Output = pid.update(Setpoint, Input);

    target_reading = Output * pwm_to_adc;
    true_light = true_light + (target_reading - true_light) * response_gain;

    noise = randi([-10, 10]); % +/-10 ADC counts
    Input = true_light + noise;

    setpoint_h(i) = Setpoint;
    input_h(i) = Input;
    output_h(i) = Output;
    fprintf('step %3d  Output=%7.3f  Input=%7.3f\n', i - 1, Output, Input);
end

figure('Name', 'PID_LightRegulator');

% Setpoint/Input are LDR ADC readings (0-1023); Output is LED PWM
% brightness (0-255) - a different physical quantity on a different scale,
% not something that's supposed to reach the same height as Setpoint. Give
% it its own axis instead of implying otherwise.
yyaxis left
plot(t, setpoint_h, 'LineWidth', 2, 'DisplayName', 'Setpoint');
hold on;
plot(t, input_h, 'LineWidth', 2, 'DisplayName', 'Input');
ylabel('LDR reading (0-1023)');

yyaxis right
plot(t, output_h, 'LineWidth', 1, 'LineStyle', '--', 'DisplayName', 'Output');
ylim([0 255]);
ylabel('LED PWM (0-255)');
hold off;

grid on;
xlabel('step');
title('PID Light Regulator');
legend('Location', 'eastoutside');
