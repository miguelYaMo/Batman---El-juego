import socket
import sys
import cv2
import mediapipe as mp

destino = ("127.0.0.1", 5005)
sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
mp_pose = mp.solutions.pose
pose = mp_pose.Pose(model_complexity=0,min_detection_confidence=0.5,min_tracking_confidence=0.5,)

def obtener_caja(frame):
    rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
    resultado = pose.process(rgb)

    if not resultado.pose_landmarks:
        return None

    puntos = [
        (p.x, p.y)
        for p in resultado.pose_landmarks.landmark
        if p.visibility > 0.5
    ]

    if len(puntos) < 6:
        return None

    xs = [p[0] for p in puntos]
    ys = [p[1] for p in puntos]

    x0 = max(min(xs), 0.0)
    y0 = max(min(ys), 0.0)
    x1 = min(max(xs), 1.0)
    y1 = min(max(ys), 1.0)

    return (x0, y0, x1, y1)

def main():
    indice_camara = int(sys.argv[1]) if len(sys.argv) > 1 else 0
    camara = cv2.VideoCapture(indice_camara)
    camara.set(cv2.CAP_PROP_FRAME_WIDTH, 640)
    camara.set(cv2.CAP_PROP_FRAME_HEIGHT, 480)

    if not camara.isOpened():
        print("No se pudo abrir la camara", indice_camara)
        return

    while True:
        ok, frame = camara.read()
        if not ok:
            break

        frame = cv2.flip(frame, 1)
        alto, ancho = frame.shape[:2]

        caja = obtener_caja(frame)
        if caja is not None:
            x0,y0,x1,y1 = caja
            cx = (x0+x1)/2
            cy = (y0+y1)/2

            mensaje = f"V,{cx:.3f},{cy:.3f}".encode()
            sock.sendto(mensaje, destino)

            cv2.rectangle(frame,(int(x0*ancho),int(y0*alto)),(int(x1*ancho),int(y1*alto)),(0,255,0),2,)
            cv2.circle(frame,(int(cx*ancho),int(cy*alto)),7,(0,0,255),-1,)
            cv2.putText(frame,f"centro: {cx:.2f}, {cy:.2f}",(10, 25),cv2.FONT_HERSHEY_SIMPLEX,0.7,(0,255,0),2,)

        cv2.imshow("Vision de Batman (Q para salir)", frame)
        tecla = cv2.waitKey(1) & 0xFF
        if tecla == ord("q") or tecla == ord("Q"):
            break

    camara.release()
    cv2.destroyAllWindows()


if __name__ == "__main__":
    main()