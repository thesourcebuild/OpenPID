% Mirrors examples-gnuplot/p_on_measurement.c: same Kp/Ki/Kd and output range, comparing
% P-on-Error, P-on-Measurement, and weighted setpoint behavior against the same
% simulated plant.
%
% Run from this directory (or add it to the MATLAB path first):
%   >> p_on_measurement

plant_gain = 0.05;
Setpoint = 100;

pidError = pid_controller(2, 5, 1, 0.1, 0, 255);
pidError.set_mode(1, 0);

pidMeasurement = pid_controller(2, 5, 1, 0.1, 0, 255);
pidMeasurement.set_proportional_mode(1); % P-on-Measurement smooths the
                                          % response to setpoint changes;
                                          % P-on-Error (default) is shown
                                          % alongside it for comparison
pidMeasurement.set_mode(1, 0);

pidWeighted = pid_controller(2, 5, 1, 0.1, 0, 255);
pidWeighted.set_setpoint_weight(0.5); % 50% P-on-Error, 50% P-on-Measurement
pidWeighted.set_mode(1, 0);

InputError = 0;
InputMeasurement = 0;
InputWeighted = 0;

N = 150;
t = (0:N-1)';
setpoint_h = zeros(N, 1);
inputE_h = zeros(N, 1);
inputM_h = zeros(N, 1);
inputW_h = zeros(N, 1);
outputE_h = zeros(N, 1);
outputM_h = zeros(N, 1);
outputW_h = zeros(N, 1);

for i = 1:N
    outE = pidError.update(Setpoint, InputError);
    InputError = InputError + (outE - InputError) * plant_gain;

    outM = pidMeasurement.update(Setpoint, InputMeasurement);
    InputMeasurement = InputMeasurement + (outM - InputMeasurement) * plant_gain;

    outW = pidWeighted.update(Setpoint, InputWeighted);
    InputWeighted = InputWeighted + (outW - InputWeighted) * plant_gain;

    setpoint_h(i) = Setpoint;
    inputE_h(i) = InputError;
    inputM_h(i) = InputMeasurement;
    inputW_h(i) = InputWeighted;
    outputE_h(i) = outE;
    outputM_h(i) = outM;
    outputW_h(i) = outW;

    fprintf(['step %3d  P_ON_ERROR: Output=%7.3f Input=%7.3f | ' ...
             'P_ON_MEASUREMENT: Output=%7.3f Input=%7.3f | ' ...
             'P_ON_WEIGHTED(0.5): Output=%7.3f Input=%7.3f\n'], ...
            i - 1, outE, InputError, outM, InputMeasurement, outW, InputWeighted);
end

figure('Name', 'PID_p_on_measurement');
plot(t, setpoint_h, 'LineWidth', 2, 'DisplayName', 'Setpoint');
hold on;
plot(t, inputE_h, 'LineWidth', 2, 'DisplayName', 'Input (error mode)');
plot(t, inputM_h, 'LineWidth', 2, 'DisplayName', 'Input (measurement mode)');
plot(t, inputW_h, 'LineWidth', 2, 'DisplayName', 'Input (weighted 0.5)');
plot(t, outputE_h, 'LineWidth', 1, 'LineStyle', '--', 'DisplayName', 'Output (error mode)');
plot(t, outputM_h, 'LineWidth', 1, 'LineStyle', '--', 'DisplayName', 'Output (measurement mode)');
plot(t, outputW_h, 'LineWidth', 1, 'LineStyle', '--', 'DisplayName', 'Output (weighted 0.5)');
hold off;

grid on;
xlabel('step');
ylabel('value');
title('PID p_on_measurement: Proportional-on-Error vs Measurement vs Weighted');
legend('Location', 'eastoutside');
