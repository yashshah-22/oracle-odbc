import __future__
import os.path

fileNames = ['OracleInsightGDSNTestEnv2.xml',
             'OracleInsightGDSNTestEnv3.xml',
             'OracleInsightGDSNTestEnv5.xml',
             'OracleInsightGDSNTestEnv2_JDBC42_API.xml', 
             'OracleInsightGDSNTestEnv3_JDBC42_API.xml', 
             'OracleInsightGDSNTestEnv5_JDBC42_API.xml']

if __name__ == "__main__":
    f_uuid = open("gdsnUUID.txt", "r")
    uuid = f_uuid.read()
    f_uuid.close()

    print('UUID: "{0}".'.format(uuid))

    for fileName in fileNames:
        if os.path.isfile(fileName):
            print('Replacing UUID on "{0}".'.format(fileName))

            f_r = open(fileName, "r")
            data = f_r.read()
            new = data.replace('7721DCECF4F3434694D488D7A62508B3', uuid[:-1])
            f_r.close()

            f_w = open(fileName, "w")
            f_w.write(new)
            f_w.close()