clear; clc; close all;

% Carpeta donde está este script (pyranometer-bpw34\matlab)
carpetaScript = fileparts(mfilename('fullpath'));

% Carpeta de datos (pyranometer-bpw34\data)
carpetaData = fullfile(carpetaScript, '..', 'data');

% En caso de no existir carpeta, se crea
if ~isfolder(carpetaData)
    mkdir(carpetaData);
end

puerto  = "COM6";
baud    = 115200;
archivo = fullfile(carpetaData, "datos_radiacion_final1.csv");   % cambia el nombre en cada prueba

if isfile(archivo)
    [ruta, nom, ext] = fileparts(archivo);
    archivo = fullfile(ruta, nom + "_" + string(datetime('now','Format','yyyyMMdd_HHmmss')) + ext);
end

s = serialport(puerto, baud);
configureTerminator(s, "LF");
flush(s);

fid = fopen(archivo, 'w');
fprintf(fid, "tiempo,n,G_cal,G_lin,G_comp,T_LM35,T_NTC,mV_G,mV_LM35,mV_NTC,mA,Est_G,Est_LM35,Est_NTC,Est_SIS,Reinicios,Uptime_s,RSSI,SNR\n");
limpiar = onCleanup(@() cierre(fid, s));

fig = figure('Name','Monitor LoRa','NumberTitle','off','Position',[100 50 900 800]);

subplot(4,1,1);
lineGL = animatedline('Color',[0.49 0.18 0.56],'LineWidth',1.2,'DisplayName','G\_lin');
lineGC = animatedline('Color',[0 0.45 0.74],'LineWidth',1.2,'DisplayName','G\_comp');
lineGK = animatedline('Color',[0.85 0.33 0.1],'LineWidth',2.0,'DisplayName','G\_cal (final)');
lineF  = animatedline('LineStyle','none','Marker','x','Color','r','MarkerSize',8,'DisplayName','Falla (cod 1 o 2)');
grid on; ylabel('W/m^2'); title('Irradiancia'); legend('show');

subplot(4,1,2);
lineTL = animatedline('Color',[0 0.45 0.74],'LineWidth',1.5,'DisplayName','LM35 (fotodiodo)');
lineTN = animatedline('Color',[0.47 0.67 0.19],'LineWidth',1.5,'DisplayName','NTC (cuerpo)');
grid on; ylabel('°C'); title('Temperatura'); legend('show');

subplot(4,1,3);
lineVG  = animatedline('Color',[0.85 0.33 0.1],'LineWidth',1.5,'DisplayName','Fotodiodo');
lineVLM = animatedline('Color',[0 0.45 0.74],'LineWidth',1.5,'DisplayName','LM35');
lineVNT = animatedline('Color',[0.47 0.67 0.19],'LineWidth',1.5,'DisplayName','NTC');
grid on; ylabel('mV'); title('Voltajes del ADC'); legend('show');

subplot(4,1,4);
lineMA = animatedline('Color',[0.3 0.3 0.3],'LineWidth',1.5);
yline(4,'--','4 mA'); yline(20,'--','20 mA'); yline(20.5,':','20.5 mA');
grid on; ylabel('mA'); xlabel('Tiempo (s)'); title('Salida 4-20 mA');

t0 = tic;
fprintf("Escuchando %s ... cierra la figura para terminar.\n", puerto);
fprintf("Guardando en %s\n", archivo);

while ishandle(fig)
    if s.NumBytesAvailable > 0
        linea = strtrim(readline(s));
        if strlength(linea) == 0
            continue;
        end
        if startsWith(linea, "#")
            disp(linea);
            continue;
        end
        v = str2double(split(linea, ","));
        % v = [1 n, 2 G_cal, 3 G_lin, 4 G_comp, 5 T_LM, 6 T_NTC, 7 mV_G, 8 mV_LM, 9 mV_NTC,
        %      10 mA, 11 Est_G, 12 Est_LM, 13 Est_NTC, 14 Est_SIS, 15 Rst, 16 Up, 17 RSSI, 18 SNR]
        if numel(v) == 18 && all(~isnan(v))
            t = toc(t0);
            fprintf(fid, "%s,%d,%.1f,%.1f,%.1f,%.1f,%.1f,%d,%d,%d,%.2f,%d,%d,%d,%d,%d,%d,%d,%.1f\n", ...
                char(datetime('now','Format','yyyy-MM-dd HH:mm:ss.SSS')), v(1:18));
            addpoints(lineGK,  t, v(2));
            addpoints(lineGL,  t, v(3));
            addpoints(lineGC,  t, v(4));
            addpoints(lineTL,  t, v(5));
            addpoints(lineTN,  t, v(6));
            addpoints(lineVG,  t, v(7));
            addpoints(lineVLM, t, v(8));
            addpoints(lineVNT, t, v(9));
            addpoints(lineMA,  t, v(10));
            if v(11) == 1 || v(11) == 2
                addpoints(lineF, t, v(2));
            end
            drawnow limitrate;
        end
    else
        pause(0.05);
    end
end

clear limpiar s;

function cierre(fid, s)
fclose(fid);
clear s;
disp("Archivo guardado y puerto cerrado.");
end